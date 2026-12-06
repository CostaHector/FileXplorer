#include "DuplicateVideoDetailsTable.h"
#include "JsonRenameRegex.h"
#include "PublicCheckMacro.h"
#include "FileTool.h"
#include "NotificatorMacro.h"
#include "PathTool.h"
#include "FileBatchOps.h"
#include "RenameWidget_Replace.h"
#include "SystemAppHelper.h"
#include <QFile>

DuplicateVideoDetailsTable::DuplicateVideoDetailsTable(QWidget* parent) //
  : CustomTableView{"RightVideoDuplicatesDetails", parent} {
  setDragDropMode(QAbstractItemView::DragDropMode::DragOnly);

  m_detailsModel = new (std::nothrow) DuplicateVideoDetailsModel{this};
  CHECK_NULLPTR_RETURN_VOID(m_detailsModel);

  m_rightSortProxy = new (std::nothrow) QSortFilterProxyModel{this};
  CHECK_NULLPTR_RETURN_VOID(m_rightSortProxy);

  m_rightSortProxy->setSourceModel(m_detailsModel);
  setModel(m_rightSortProxy);

  m_seachInEverything = new (std::nothrow) QAction(QIcon(":/TopSideToolBar/_SEARCH_IN_EVERYTHING"), tr("Search in Everything"));
  CHECK_NULLPTR_RETURN_VOID(m_seachInEverything)
  m_seachInEverything->setShortcut(QKeySequence(Qt::Key::Key_F9));
  m_seachInEverything->setShortcutVisibleInContextMenu(true);
  m_seachInEverything->setToolTip(
      QString("<b>%1 (%2)</b><br/>Search selected item file name in everything.").arg(m_seachInEverything->text(), m_seachInEverything->shortcut().toString()));

  // selection function
  m_recycleSelections = new (std::nothrow) QAction(QIcon{":img/MOVE_TO_TRASH_BIN"}, tr("Recycle"));
  CHECK_NULLPTR_RETURN_VOID(m_recycleSelections);
  m_recycleSelections->setShortcut(QKeySequence(Qt::Key_Delete));
  m_recycleSelections->setToolTip(QString("(%1) Move selected items to recycle bin").arg(m_recycleSelections->shortcut().toString()));

  m_renameSelectionsReplace = new (std::nothrow) QAction(QIcon(":img/NAME_STR_REPLACER_PATH"), tr("Rename Replace"));
  CHECK_NULLPTR_RETURN_VOID(m_renameSelectionsReplace);
  m_renameSelectionsReplace->setShortcut(QKeySequence(Qt::KeyboardModifier::ControlModifier | Qt::KeyboardModifier::ShiftModifier | Qt::Key::Key_R));
  m_renameSelectionsReplace->setToolTip(QString("<b>%1 (%2)</b><br/> Replace a substring in file name with another string.")
                                            .arg(m_renameSelectionsReplace->text(), m_renameSelectionsReplace->shortcut().toString()));

  subscribe();

  InitTableView();
  setSortingEnabled(true);

  QList<QAction *> exclusiveActs {
      m_seachInEverything,       //
      m_recycleSelections,       //
      m_renameSelectionsReplace, //
  };
  addActions(exclusiveActs);
  PushFrontExclusiveActions(exclusiveActs);
}

QStringList DuplicateVideoDetailsTable::selectedFilesFullPath() const {
  const QModelIndexList srcIndexes = selectedRowsSource();
  return m_detailsModel->filesFullPath(srcIndexes);
}

bool DuplicateVideoDetailsTable::on_effectiveNameCopiedForEverything(const QModelIndex& proInd) const {
  if (!proInd.isValid()) {
    return false;
  }
  const auto& srcIndex = m_rightSortProxy->mapToSource(proInd);
  if (!srcIndex.isValid()) {
    return false;
  }
  const QString& name = m_detailsModel->fileNameUsedForToolEverything(srcIndex);
  return FileTool::CopyTextToSystemClipboard(name);
}

bool DuplicateVideoDetailsTable::on_cellDoubleClicked(const QModelIndex& proInd) const {
  if (!proInd.isValid()) {
    return false;
  }
  const auto& srcIndex = m_rightSortProxy->mapToSource(proInd);
  if (!srcIndex.isValid()) {
    return false;
  }
  const QString& filepath = m_detailsModel->filePath(srcIndex);
  if (!QFile::exists(filepath)) {
    return false;
  }
  return FileTool::OpenLocalFileUsingDesktopService(filepath);
}

bool DuplicateVideoDetailsTable::setSharedMember(GroupedDupVidListArr* pGroupedVidsList,
                                                 DuplicateVideoDetectionCriteria::DVCriteriaE* pCurDifferType) {
  CHECK_NULLPTR_RETURN_FALSE(pGroupedVidsList);
  CHECK_NULLPTR_RETURN_FALSE(pCurDifferType);
  return m_detailsModel->SetSharedMemberSrc(pGroupedVidsList, pCurDifferType);
}

bool DuplicateVideoDetailsTable::on_Rename(AdvanceRenamer& renameWid) {
  const QModelIndexList srcIndexes = selectedRowsSource();
  const int selectedCnt = srcIndexes.size();
  if (selectedCnt < 1) {
    LOG_INFO_NP("Rename", "skipped: selection is empty");
    return false;
  }
  QStringList vidsFullPath;
  vidsFullPath.reserve(selectedCnt);
  for (const QModelIndex& srcInd : srcIndexes) {
    vidsFullPath.push_back(m_detailsModel->filePath(srcInd));
  }
  QString prepath;
  QStringList rels;
  std::tie(prepath, rels) = PathTool::GetLAndRels(vidsFullPath);
  if (prepath.isEmpty()) {
    LOG_WARN_NP("Rename", "prepath is empty");
    return false;
  }

  const FileBatchOps::OpOutcome outcome = FileBatchOps::RenameSelectedWithRelated(renameWid, prepath, rels);
  if (outcome.result == FileBatchOps::OpStatus::SKIP) {
    LOG_INFO_P("Rename", "User cancel rename %d item(s)", outcome.count);
    return false;
  }
  return true;
}

bool DuplicateVideoDetailsTable::on_RecycleSelection() {
  const QModelIndexList srcIndexes = selectedRowsSource();
  const int selectedCnt = srcIndexes.size();
  if (selectedCnt < 1) {
    LOG_INFO_NP("Recycle", "skipped: selection is empty");
    return false;
  }
  const QStringList vidsFullPath{m_detailsModel->filesFullPath(srcIndexes)};

  QString prepath;
  QStringList rels;
  std::tie(prepath, rels) = PathTool::GetLAndRels(vidsFullPath);

  FileBatchOps::OpOutcome recycleOutcome = FileBatchOps::MoveToTrashSelectedWithRelated(prepath, rels);
  bool bRecycleSucceed{false};
  int affectedFilesCnt{-1};
  switch (recycleOutcome.result) {
    case FileBatchOps::OpStatus::PARTIAL_FAILED:{
      affectedFilesCnt = -1;
      bRecycleSucceed = false;
      break;
    }
    case FileBatchOps::OpStatus::SKIP: { // Nothing need to recycle or user cancel
      affectedFilesCnt = 0;
      return true;
    }
    case FileBatchOps::OpStatus::ALL_SUCCEED: {
      affectedFilesCnt = recycleOutcome.count;
      bRecycleSucceed = true;
      break;
    }
    default:
      break;
  }
  const int recycleRowCnt = m_detailsModel->AfterVideoFilesRecycled(srcIndexes);
  LOG_OE_P(bRecycleSucceed, "Recycle", "recycle %d expanded json/img/video items, rows[%d]", affectedFilesCnt, recycleRowCnt);
  return bRecycleSucceed;
}

int DuplicateVideoDetailsTable::onLeftVideoGroupsTableSelectionChanged(int newRow) {
  return m_detailsModel->onChangeDetailIndex(newRow);
}

void DuplicateVideoDetailsTable::subscribe() {
  connect(this, &QTableView::doubleClicked, this, &DuplicateVideoDetailsTable::on_cellDoubleClicked);
  connect(m_seachInEverything, &QAction::triggered, this, &DuplicateVideoDetailsTable::on_SearchInEverything);
  connect(m_recycleSelections, &QAction::triggered, this, &DuplicateVideoDetailsTable::on_RecycleSelection);
  connect(m_renameSelectionsReplace, &QAction::triggered, this, &DuplicateVideoDetailsTable::on_RenameReplace);
}

bool DuplicateVideoDetailsTable::on_RenameReplace() {
  RenameWidget_Replace pReplacer;
  return on_Rename(pReplacer);
}

bool DuplicateVideoDetailsTable::on_SearchInEverything() {
  QModelIndex srcInd = currentIndexSource();
  QString fileName = m_detailsModel->fileName(srcInd);
  QString fileBaseName = PathTool::GetBaseName(fileName);
  QString forSearch = fileBaseName.replace(JSON_RENAME_REGEX::INVALID_GOOGLE_SEARCH_LETTER, " ");
  return SystemAppHelper::SearchKeyword(forSearch, true);
}