#include "NavigationAndAddressBar.h"
#include "AddressBarActions.h"
#include "RightClickMenuActions.h"
#include "MovieWallServer.h"
#include "PublicCheckMacro.h"
#include "InputDialogHelper.h"
#include "NotificatorMacro.h"

#include <QFileSystemModel>
#include <QLayout>
#include <QKeySequence>
#include <QDesktopServices>

NavigationAndAddressBar::NavigationAndAddressBar(const QString& title, QWidget* parent)  //
    : QToolBar{title, parent} {
  CHECK_NULLPTR_RETURN_VOID(parent)

  m_addressLine = new (std::nothrow) AddressELineEdit{this};
  CHECK_NULLPTR_RETURN_VOID(m_addressLine)
  m_addressLine->setSizePolicy(QSizePolicy::Policy::Expanding, QSizePolicy::Policy::Preferred);

  m_fsFilterBtn = new (std::nothrow) TypeFilterButton{ModelFilterE::FILE_SYSTEM, this};
  CHECK_NULLPTR_RETURN_VOID(m_fsFilterBtn)

  m_fsSearchComboBox = new (std::nothrow) QComboBox{this};
  m_fsSearchComboBox->setEditable(true);
  m_fsSearchComboBox->setInsertPolicy(QComboBox::InsertPolicy::InsertAtTop);
  m_fsSearchComboBox->setSizePolicy(QSizePolicy::Policy::Preferred, QSizePolicy::Policy::Preferred);
  m_fsSearchComboBox->setPlaceholderText("Search items here");
  {
    QLineEdit* fsSearchLE = m_fsSearchComboBox->lineEdit();
    CHECK_NULLPTR_RETURN_VOID(fsSearchLE);
    fsSearchLE->setPlaceholderText(m_fsSearchComboBox->placeholderText());
    fsSearchLE->addAction(QIcon(":img/SEARCH"), QLineEdit::LeadingPosition);
    fsSearchLE->setClearButtonEnabled(true);
    fsSearchLE->setToolTip(
        QString("<b>%1</b><br/>").arg(tr("Search")) +
        "For FileSystemModel(wildcard) e.g., *target*\n"
        "For SceneModel(plain) e.g., target\n"
        "For JsonModel(Regex) e.g., target1.*?target2");
  }

  addActions(g_addressBarActions().ADDRESS_CONTROLS->actions());
  addSeparator();

  addWidget(m_addressLine);
  addAction(RightClickMenuActions::GetInst()._FORCE_REFRESH_FILESYSTEMMODEL);
  mOpenMovieWall = addAction(QIcon{":img/OPEN_MOVIE_WALL"}, tr("Open Movie Wall"));
  CHECK_NULLPTR_RETURN_VOID(mOpenMovieWall);
  mOpenMovieWall->setCheckable(true);
  mOpenMovieWall->setChecked(false);
  mOpenMovieWall->setToolTip(QString{"<b>%1 (%2)</b><br/>Browse the movies in current directory as a poster wall in your default browser."}
                                 .arg(mOpenMovieWall->text(), mOpenMovieWall->shortcut().toString()));
  addSeparator();

  {
    mIterPrevFolderAct = addAction(QIcon{":img/ITERATE_PREVIOUS_FOLDER"}, tr("Previous folder"));
    mIterPrevFolderAct->setShortcut(QKeySequence{Qt::ControlModifier | Qt::Key_BracketLeft});
    mIterPrevFolderAct->setToolTip(QString{"<b>%1 (%2)</b><br/>Go to the previous sibling folder."}
                                       .arg(mIterPrevFolderAct->text(), mIterPrevFolderAct->shortcut().toString()));
    mIterNextFolderAct = addAction(QIcon{":img/ITERATE_NEXT_FOLDER"}, tr("Next folder"));
    mIterNextFolderAct->setShortcut(QKeySequence{Qt::ControlModifier | Qt::Key_BracketRight});
    mIterNextFolderAct->setToolTip(QString{"<b>%1 (%2)</b><br/>Go to the next sibling folder."}
                                       .arg(mIterNextFolderAct->text(), mIterNextFolderAct->shortcut().toString()));
  }
  addSeparator();

  addWidget(m_fsFilterBtn);
  addSeparator();
  addWidget(m_fsSearchComboBox);

  layout()->setSpacing(0);
  layout()->setContentsMargins(0, 0, 0, 0);
  InitEventWhenViewChanged();
}

void NavigationAndAddressBar::BindFileSystemViewCallback(T_IntoNewPath IntoNewPath,
                                                         T_on_searchTextChanged on_searchTextChanged,
                                                         T_on_searchEnterKey on_searchEnterKey,
                                                         QFileSystemModel* _fsm) {
  m_IntoNewPath = IntoNewPath;
  m_on_searchTextChanged = on_searchTextChanged;
  m_on_searchEnterKey = on_searchEnterKey;

  // initial
  _fsm->setFilter(m_fsFilterBtn->curDirFilters());
  _fsm->setNameFilterDisables(m_fsFilterBtn->curGrayOrHideUnpassItem());

  // subscribe
  connect(m_fsFilterBtn, &TypeFilterButton::filterChanged, _fsm, &QFileSystemModel::setFilter);
  connect(m_fsFilterBtn, &TypeFilterButton::nameFilterDisablesChanged, _fsm, &QFileSystemModel::setNameFilterDisables);
}

void NavigationAndAddressBar::InitEventWhenViewChanged() {
  connect(g_addressBarActions()._BACK_TO, &QAction::triggered, this, &NavigationAndAddressBar::onBackward);
  connect(g_addressBarActions()._FORWARD_TO, &QAction::triggered, this, &NavigationAndAddressBar::onForward);
  connect(g_addressBarActions()._UP_TO, &QAction::triggered, this, &NavigationAndAddressBar::onUpTo);

  connect(mIterPrevFolderAct, &QAction::triggered, this, &NavigationAndAddressBar::onIteratorToLastFolder);
  connect(mIterNextFolderAct, &QAction::triggered, this, &NavigationAndAddressBar::onIteratorToNextFolder);

  connect(m_fsSearchComboBox->lineEdit(), &QLineEdit::textChanged, this, &NavigationAndAddressBar::onSearchTextChanged);
  connect(m_fsSearchComboBox->lineEdit(), &QLineEdit::returnPressed, this, &NavigationAndAddressBar::onSearchTextReturnPressed);

  connect(mOpenMovieWall, &QAction::toggled, this, &NavigationAndAddressBar::onToggleMovieWall);
}

bool NavigationAndAddressBar::onBackward() {
  if (!m_pathRD.undoPathAvailable()) {
    LOG_D("[Skip] backward paths pool empty");
    return false;
  }
  bool backwardRes{false};
  const QString& undoPath = m_pathRD.onUndoPath();
  if (m_IntoNewPath != nullptr) {
    backwardRes = m_IntoNewPath(undoPath, false);
  }
  return backwardRes;
}

bool NavigationAndAddressBar::onForward() {
  if (!m_pathRD.redoPathAvailable()) {
    LOG_D("[Skip] Forward paths pool empty");
    return false;
  }
  bool forwardRes{false};
  const QString& redoPath = m_pathRD.onRedoPath();
  if (m_IntoNewPath != nullptr) {
    forwardRes = m_IntoNewPath(redoPath, false);
  }
  return forwardRes;
}

bool NavigationAndAddressBar::onUpTo() {
  bool isParentSameAsCurrent = false;
  const QString& parentPath = m_addressLine->parentPath(&isParentSameAsCurrent);
  if (isParentSameAsCurrent) {
    return false;
  }

  bool upRes{false};
  if (m_IntoNewPath != nullptr) {
    upRes = m_IntoNewPath(parentPath, true);
  }
  return upRes;
}

bool NavigationAndAddressBar::onIteratorToAnotherFolderCore(bool isNext) {
  QString parentPath;
  QString curDirName = PathTool::GetPrepathAndFileName(m_addressLine->pathFromLineEdit(), parentPath);

  const QString& newDir = isNext ? mFolderNxtLstIt.next(parentPath, curDirName) : mFolderNxtLstIt.last(parentPath, curDirName);
  if (newDir.isEmpty()) {
    LOG_D("skip empty dir[%s]", qPrintable(parentPath));
    return false;
  }
  if (curDirName == newDir) {
    LOG_D("skip same dir[%s/%s]", qPrintable(parentPath), qPrintable(curDirName));
    return false;
  }
  const QString newPath = PathTool::Path2Join(parentPath, newDir);
  bool intoRes{false};
  if (m_IntoNewPath != nullptr) {
    intoRes = m_IntoNewPath(newPath, true);
  } else {
    LOG_W("m_IntoNewPath is nullptr");
    return false;
  }
  return intoRes;
}

bool NavigationAndAddressBar::onIteratorToNextFolder() {
  return onIteratorToAnotherFolderCore(true);
}
bool NavigationAndAddressBar::onIteratorToLastFolder() {
  return onIteratorToAnotherFolderCore(false);
}

bool NavigationAndAddressBar::onSearchTextChanged() {
  if (m_on_searchTextChanged != nullptr) {
    m_on_searchTextChanged(m_fsSearchComboBox->currentText());
  }
  return true;
}
bool NavigationAndAddressBar::onSearchTextReturnPressed() {
  if (m_on_searchEnterKey != nullptr) {
    m_on_searchEnterKey(m_fsSearchComboBox->currentText());
  }
  return true;
}

bool NavigationAndAddressBar::onToggleMovieWall(bool bLauchServer) {
  if (!bLauchServer) {
    // 停止服务
    if (mMovieWallServer != nullptr) {
      mMovieWallServer->stop();
    }
    return true;
  }
  if (mMovieWallServer == nullptr) {
    mMovieWallServer = new MovieWallServer{this, true};
  }
  const QString rootPath{m_addressLine->pathFromLineEdit()};
  const bool bSubdirectories = mMovieWallServer->isIncludeSubdirectory();
  if (bSubdirectories && PathTool::isPathAtShallowDepth(rootPath)) {
    const QString title{"This May Take a While - Large Directory Warning"};
    const QString msg{"The target path is near the drive root, and 'Include subdirectories' is enabled. Building the poster wall may take a while."};
    const QString& informativeText{rootPath};
    if (!InputDialogHelper::YesOrCancelBox(QMessageBox::Icon::Warning, QIcon{":img/SAND_GLASS"}, title, msg, informativeText, "")) {
      // Potential large directory
      LOG_INFO_P("User canceled setting root path", "large directory:[%s]", qPrintable(rootPath));
      return false;
    }
  }
  mMovieWallServer->setRootPath(rootPath);
  mMovieWallServer->start(MovieWallServer::DEFAULT_MOVIE_WALL_PORT);
  QDesktopServices::openUrl(QUrl(mMovieWallServer->urlAddress()));
  return true;
}