#include "ClickableTextBrowser.h"
#include "FdBasedDb.h"
#include "CastBaseDb.h"
#include "BrowserKey.h"
#include "Configuration.h"
#include "NotificatorMacro.h"
#include "JsonRenameRegex.h"
#include "SystemPath.h"
#include "PublicVariable.h"
#include "PublicCheckMacro.h"
#include "FileTool.h"
#include "StringTool.h"
#include "ImageTool.h"
#include "DetailBrowserHelper.h"
#include "RecognizeGuest.h"

#include <QInputDialog>
#include <QTextDocument>
#include <QTextCursor>
#include <QSqlField>
#include <QDrag>
#include <QMimeData>

constexpr int ClickableTextBrowser::MIN_SINGLE_SEARCH_PATTERN_LEN;
constexpr int ClickableTextBrowser::MIN_EACH_KEYWORD_LEN;

ClickableTextBrowser::ClickableTextBrowser(QWidget* parent)  //
  : QTextBrowser{parent} {
  mCastVideosVisisble = getConfig(BrowserKey::CAST_PREVIEW_BROWSER_SHOW_RELATED_VIDEOS).toBool();
  mCastImagesVisisble = getConfig(BrowserKey::CAST_PREVIEW_BROWSER_SHOW_RELATED_IMAGES).toBool();
  setOpenLinks(false);
  setOpenExternalLinks(true);

  mCurIconSizeIndex = IMAGE_SIZE::GetInitialScaledSize("ClickableTextBrowser");  // [0, WHEEL_CANDIDATES_N)
  mIconSize = IMAGE_SIZE::ICON_SIZE_CANDIDATES[mCurIconSizeIndex];

  QAction* m_translateSelection = new QAction(QIcon{":/TopSideToolBar/LANGUAGE"}, tr("Translate"), this);
  m_translateSelection->setShortcut(QKeySequence(Qt::ControlModifier | Qt::Key_T));
  m_translateSelection->setToolTip(QString{"<b>%1 (%2)</b><br/>Translate for currently selected text into Chinese(zh-cn)"}//
                                       .arg(m_translateSelection->text(), m_translateSelection->shortcut().toString()));
  m_translateSelection->setShortcutContext(Qt::WidgetWithChildrenShortcut);

  QAction * searchCurTextAct = new QAction{QIcon{":img/SEARCH"}, tr("Search Current Text"), this};
  searchCurTextAct->setToolTip(QString{"<b>%1 (%2)</b><br/>Search for currently selected text in database"}//
                                   .arg(searchCurTextAct->text(), searchCurTextAct->shortcut().toString()));

  QAction *searchMultipleTextsAct = new QAction{QIcon{":img/SEARCH_MULTI_KEYWORDS"}, tr("Search Multiple Texts"), this};
  searchMultipleTextsAct->setShortcut(QKeySequence(Qt::ControlModifier | Qt::Key_F));
  searchMultipleTextsAct->setToolTip(QString{"<b>%1 (%2)</b><br/>Search for multiple selected texts (order insensitive) in database"}//
                                         .arg(searchMultipleTextsAct->text(), searchMultipleTextsAct->shortcut().toString()));

  QAction *advancedTextAct = new QAction{QIcon{":img/SEARCH_CHOICE"}, tr("Advanced Text Search"), this};
  advancedTextAct->setToolTip(QString{"<b>%1 (%2)</b><br/>Provides multiple search options and allows editing WHERE clause before executing search"}
                                  .arg(advancedTextAct->text(), advancedTextAct->shortcut().toString()));

  QAction *clearAllSelectionsAct = new QAction{QIcon{":/TopSideToolBar/SELECT_NONE"}, tr("Clear All Selections"), this};
  clearAllSelectionsAct->setShortcut(QKeySequence(Qt::AltModifier | Qt::Key_3));
  clearAllSelectionsAct->setToolTip(QString{"<b>%1 (%2)</b><br/>Clear all text selections in current browser"}//
                                        .arg(clearAllSelectionsAct->text(), clearAllSelectionsAct->shortcut().toString()));

  QAction *editorModeAct = new QAction{QIcon{":img/EDITOR_MODE"}, tr("Editor Mode"), this};
  editorModeAct->setToolTip(QString{"<b>%1 (%2)</b><br/>Toggle editor/viewer mode"}//
                                .arg(editorModeAct->text(), editorModeAct->shortcut().toString()));
  editorModeAct->setCheckable(true);
  editorModeAct->setChecked(false);
  setReadOnly(!editorModeAct->isChecked());

  QAction *addSelections2CastTableAct = new QAction{QIcon{":img/CAST_VIEW"}, tr("Add to CAST table"), this};
  addSelections2CastTableAct->setToolTip(QString{"<b>%1 (%2)</b><br/>Add current multi-selection text as casts name to `CAST` Table"}//
                                             .arg(addSelections2CastTableAct->text(), addSelections2CastTableAct->shortcut().toString()));

  QAction *copyCurSelectedTextAct = new QAction{QIcon{":img/COPY_TEXT"}, tr("Copy Current Selected Text"), this};
  copyCurSelectedTextAct->setShortcut(QKeySequence(Qt::AltModifier | Qt::Key_1));
  copyCurSelectedTextAct->setToolTip(QString{"<b>%1 (%2)</b><br/>Copy the selected text to system clipboard"}//
                                         .arg(copyCurSelectedTextAct->text(), copyCurSelectedTextAct->shortcut().toString()));

  QAction *copyAllSelectedTextAct = new QAction{QIcon{":img/COPY_ALL_TEXT"}, tr("Copy All Selected Text"), this};
  copyAllSelectedTextAct->setShortcut(QKeySequence(Qt::AltModifier | Qt::Key_2));
  copyAllSelectedTextAct->setToolTip(QString{"<b>%1 (%2)</b><br/>Copy all selected text(s) to system clipboard"}//
                                         .arg(copyAllSelectedTextAct->text(), copyAllSelectedTextAct->shortcut().toString()));

  {
    m_floatingToolbar = new (std::nothrow) QToolBar{"Browser search toolbar", viewport()};
    m_floatingToolbar->setOrientation(Qt::Orientation::Vertical);
    m_floatingToolbar->setToolButtonStyle(Qt::ToolButtonStyle::ToolButtonIconOnly);
    m_floatingToolbar->setMovable(false);
    m_floatingToolbar->setFloatable(false);
    m_floatingToolbar->setAutoFillBackground(true);
    m_floatingToolbar->raise();
    m_floatingToolbar->addAction(copyCurSelectedTextAct);
    m_floatingToolbar->addAction(searchCurTextAct);
    m_floatingToolbar->addAction(addSelections2CastTableAct);
    m_floatingToolbar->addSeparator();
    m_floatingToolbar->addAction(searchMultipleTextsAct);
    m_floatingToolbar->addSeparator();
    m_floatingToolbar->addAction(clearAllSelectionsAct);

    m_browserMenu = new (std::nothrow) QMenu{"Browser search menu", parent};
    m_browserMenu->setToolTipsVisible(true);
    m_browserMenu->addAction(copyCurSelectedTextAct);
    m_browserMenu->addAction(copyAllSelectedTextAct);
    m_browserMenu->addSeparator();
    m_browserMenu->addAction(searchCurTextAct);
    m_browserMenu->addAction(searchMultipleTextsAct);
    m_browserMenu->addAction(advancedTextAct);
    m_browserMenu->addSeparator();
    m_browserMenu->addAction(addSelections2CastTableAct);
    m_browserMenu->addAction(editorModeAct);
    m_browserMenu->addSeparator();
    m_browserMenu->addAction(clearAllSelectionsAct);
    m_browserMenu->addAction(m_translateSelection);

    this->addAction(m_translateSelection);
  }

  connect(m_translateSelection, &QAction::triggered, this, &ClickableTextBrowser::onTranslateSelectionReq);
  connect(searchCurTextAct, &QAction::triggered, this, &ClickableTextBrowser::onSearchSelectionReq);
  connect(advancedTextAct, &QAction::triggered, this, &ClickableTextBrowser::onSearchSelectionAdvanceReq);
  connect(searchMultipleTextsAct, &QAction::triggered, this, &ClickableTextBrowser::onSearchMultiSelectionReq);
  connect(clearAllSelectionsAct, &QAction::triggered, this, &ClickableTextBrowser::ClearAllSelections);
  connect(editorModeAct, &QAction::triggered, this, [this](bool bEditable) { setReadOnly(!bEditable); });
  connect(copyCurSelectedTextAct, &QAction::triggered, this, [this](){ FileTool::CopyTextToSystemClipboard(GetCurrentSelectedText()); });
  connect(copyAllSelectedTextAct, &QAction::triggered, this, [this](){ FileTool::CopyTextToSystemClipboard(GetMultiSelectedTexts().join(' ')); });
  connect(addSelections2CastTableAct, &QAction::triggered, this, &ClickableTextBrowser::onAppendMultiSelectionToCastDbReq);
  connect(this, &QTextBrowser::anchorClicked, this, &ClickableTextBrowser::onAnchorClicked);

  QTimer::singleShot(0, this, [this]() { AdjustButtonPosition(); });
}

ClickableTextBrowser::~ClickableTextBrowser() {
  IMAGE_SIZE::SaveInitialScaledSize("ClickableTextBrowser", mCurIconSizeIndex);
  setConfig(BrowserKey::CAST_PREVIEW_BROWSER_SHOW_RELATED_VIDEOS, mCastVideosVisisble);
  setConfig(BrowserKey::CAST_PREVIEW_BROWSER_SHOW_RELATED_IMAGES, mCastImagesVisisble);
}

void ClickableTextBrowser::wheelEvent(QWheelEvent* event) {
  if (event->modifiers() == Qt::ControlModifier) {
    QPoint numDegrees = event->angleDelta() / 8;
    if (!numDegrees.isNull()) {
      int numSteps = numDegrees.y() / 15;
      int newSizeIndex = mCurIconSizeIndex + (numSteps > 0 ? 1 : -1);
      if (newSizeIndex < 0) {
        return;
      } else if (newSizeIndex >= IMAGE_SIZE::ICON_SIZE_CANDIDATES_N) {
        return;
      }
      mCurIconSizeIndex = newSizeIndex;
      mIconSize = IMAGE_SIZE::ICON_SIZE_CANDIDATES[mCurIconSizeIndex];
      LOG_OK_P("[Change] Icon size", "%d x %d", mIconSize.width(), mIconSize.height());
      QString htmlContents = toHtml();
      UpdateImagesSizeInHtmlSrc(htmlContents, mIconSize);
      setHtml(htmlContents);
      emit iconSizeChanged(mIconSize);
      event->accept();
      return;
    }
  }
  QTextBrowser::wheelEvent(event);
}

bool ClickableTextBrowser::onAnchorClicked(const QUrl& url) {
  if (url.isLocalFile()) {
    return FileTool::OpenLocalFile(url.toLocalFile());
  }
  bool hideOrShowRelated{false};
  const QString& urlSchema = url.scheme();
  const QString& urlPath = url.path();
  if (urlSchema == UrlSchema::HIDE_RELATED) {
    if (urlPath == "Videos") {
      mCastVideosVisisble = !mCastVideosVisisble;
      UpdateHtmlContents();
    } else if (urlPath == "Images") {
      mCastImagesVisisble = !mCastImagesVisisble;
      UpdateHtmlContents();
    }
  } else if (urlSchema == UrlSchema::COPY_LINE) {
    return DetailBrowserHelper::AppendSqlRecordToClipboard(url.path());
  } else if (urlSchema == UrlSchema::CLEAR_CLIPBOARD) {
    return DetailBrowserHelper::ClearTextInClipboard();
  }
  return true;
}

QString ClickableTextBrowser::FormatSearchSentence(QString text) {
  text = text.trimmed();
  if (text.isEmpty()) {
    return "%";
  }
  static const QRegularExpression SPACES_AMPERSAND{R"(\s*&\s*)"};
  text.replace(JSON_RENAME_REGEX::AND_COMP, QChar{'&'});
  text.replace(',', QChar{'&'});
  text.replace(SPACES_AMPERSAND, QChar{'%'});
  return '%' + text + '%';
}

void ClickableTextBrowser::AdjustButtonPosition() {
  if (m_floatingToolbar == nullptr) {
    return;
  }
  m_floatingToolbar->move(width() - m_floatingToolbar->width() - 16, height() - m_floatingToolbar->height() - 16);
  m_floatingToolbar->raise();
}

void ClickableTextBrowser::contextMenuEvent(QContextMenuEvent *event) {
  CHECK_NULLPTR_RETURN_VOID(event);
  if (m_browserMenu != nullptr) {
    m_browserMenu->popup(event->globalPos());
  }
  event->accept();
}

void ClickableTextBrowser::onSearchSelectionReq() {
  const QString& searchKeyString{FormatSearchSentence(GetCurrentSelectedText())};
  if (searchKeyString.size() < MIN_SINGLE_SEARCH_PATTERN_LEN) {
    LOG_WARN_NP("Skip search, too short searchText:", searchKeyString);
    return;
  }
  LOG_D("Search:[%s]", qPrintable(searchKeyString));
  SearchAndAppendParagraphOfResult(FdBasedDb::WHERE_NAME_CORE_TEMPLATE.arg(searchKeyString));
}

void ClickableTextBrowser::onTranslateSelectionReq() {
  QString text = GetCurrentSelectedText();
  auto& inst = RecognizeGuest::GetInst();
  inst.PostTranslateText(text);
}

void ClickableTextBrowser::onSearchSelectionAdvanceReq() {
  QStringList candidates;
  candidates.reserve(3);

  QString rawSelectedStr{GetCurrentSelectedText().trimmed()};
  candidates.push_back(FormatSearchSentence(rawSelectedStr));
  candidates.push_back(rawSelectedStr);              // full match
  candidates.push_back('%' + rawSelectedStr + '%');  // contains

  bool bAccept = false;
  QString searchKeyString;
#ifdef RUNNING_UNIT_TESTS
  std::tie(bAccept, searchKeyString) = UserSpecifiedBrowerInteractMock::mockSearchKeyString();
#else
  searchKeyString =                                                                                                        //
      QInputDialog::getItem(this,                                                                                          //
                            "Search from below text?",                                                                     //
                            "There are " + QString::number(candidates.size()) + "candidates you can use as following...",  //
                            candidates, 0, true, &bAccept);
#endif
  if (!bAccept) {
    LOG_D("User cancel search by selection");
    return;
  }
  if (searchKeyString.size() < MIN_SINGLE_SEARCH_PATTERN_LEN) {
    LOG_WARN_P("[Skip search] too short", "searchText[%s] should >= %d chars]", qPrintable(searchKeyString), MIN_SINGLE_SEARCH_PATTERN_LEN);
    return;
  }
  LOG_D("Search:[%s]", qPrintable(searchKeyString));
  SearchAndAppendParagraphOfResult(FdBasedDb::WHERE_NAME_CORE_TEMPLATE.arg(searchKeyString));
}

void ClickableTextBrowser::onSearchMultiSelectionReq() {
  const QStringList keywords = GetMultiSelectedTexts();
  if (keywords.isEmpty()) {
    return;
  }
  bool bNeedSearchDb{false};
  const QString whereClause = BuildMultiKeywordLikeCondition(keywords, bNeedSearchDb);
  if (!bNeedSearchDb) {
    LOG_WARN_P("[Skip search] too short", "Max Sub-Conditon keyword of whereClause[%s] should >= %d chars]", qPrintable(whereClause),
               MIN_EACH_KEYWORD_LEN);
    return;
  }
  LOG_D("Search:[%s]", qPrintable(whereClause));
  SearchAndAppendParagraphOfResult(whereClause);
}

int ClickableTextBrowser::onAppendMultiSelectionToCastDbReq() {
  QStringList keywords = GetMultiSelectedTexts();
  StringTool::SearchHistoryListProc(keywords);
  const QString& rawStringFromSelection{keywords.join(StringTool::PERFS_VIDS_IMGS_SPLIT_CHAR)};
  bool bAccept = false;
  QString perfsText;
#ifdef RUNNING_UNIT_TESTS
  std::tie(bAccept, perfsText) = UserSpecifiedBrowerInteractMock::mockMultiLinePerfsText();
#else
  constexpr const char LABEL_TEXT_ARRAY[] {
      R"(Example 1(freqName):
Guardiola
Hugh Jackman

Example 2(freqName, alias):
Guardiola, Pep
Hugh Jackman, Wolverine

Example 3(freqName, alias; ori):
Guardiola, Pep; Football
Hugh Jackman, Wolverine;Movie)"
  };

  perfsText = QInputDialog::getMultiLineText(this, "Input casts below", LABEL_TEXT_ARRAY, rawStringFromSelection, &bAccept);
#endif
  if (!bAccept) {
    LOG_OK_NP("[skip] User cancel append", "return");
    return 0;
  }

  int insertOrUpdateCnt = 0;
#ifdef RUNNING_UNIT_TESTS
  insertOrUpdateCnt = perfsText.split('\n', Qt::SplitBehaviorFlags::SkipEmptyParts).size();
#else
  CastBaseDb castDb{SystemPath::PEFORMERS_DATABASE(), "CAST_CONNECTION_ADD_ONLY"};
  const auto db = castDb.GetDb();
  if (!db.tables().contains(DB_TABLE::PERFORMERS)) {
    LOG_ERR_NP("[Abort] Cast Table not exist", DB_TABLE::PERFORMERS);
    return -1;
  }
  insertOrUpdateCnt = castDb.AppendCastFromMultiLineInput(perfsText);
  if (insertOrUpdateCnt < FD_OK) {
    LOG_ERR_P("[Failed] Cast Inserted/Update", "errorCode: %d", insertOrUpdateCnt);
    return insertOrUpdateCnt;
  }
#endif
  LOG_OK_P("[Ok]Cast Inserted/Update", "%d casts added as follows:%s", insertOrUpdateCnt, qPrintable(perfsText));
  return insertOrUpdateCnt;
}

void ClickableTextBrowser::mouseDoubleClickEvent(QMouseEvent* e) {
  CHECK_NULLPTR_RETURN_VOID(e);
  if (e->button() == Qt::LeftButton) {
    QTextCursor cursor = textCursor();
    cursor.select(QTextCursor::WordUnderCursor);
    AppendASelection(cursor);
    e->accept();
  }
  QTextBrowser::mouseDoubleClickEvent(e);
}

void ClickableTextBrowser::mousePressEvent(QMouseEvent* e) {
  CHECK_NULLPTR_RETURN_VOID(e);
  if (e->button() == Qt::LeftButton) {
    mbDragging = true;
    mDraggingStartPos = e->pos();
  }
  QTextBrowser::mousePressEvent(e);
}

void ClickableTextBrowser::mouseMoveEvent(QMouseEvent* e) {
  CHECK_NULLPTR_RETURN_VOID(e);
  if (!mbDragging) {
    if (e->buttons() & Qt::LeftButton) {
      const QString& curString = GetCurrentSelectedText();
      if (!curString.isEmpty()) {
        e->accept();
#ifdef RUNNING_UNIT_TESTS
        return;
#endif
        QMimeData* mimeData = new (std::nothrow) QMimeData;
        CHECK_NULLPTR_RETURN_VOID(mimeData);
        mimeData->setText(curString);
        QDrag* drag = new (std::nothrow) QDrag{this};
        CHECK_NULLPTR_RETURN_VOID(drag);
        drag->setMimeData(mimeData);
        drag->exec(Qt::CopyAction);
      }
    }
  }
  QTextBrowser::mouseMoveEvent(e);
}

void ClickableTextBrowser::mouseReleaseEvent(QMouseEvent* e) {
  if (e->button() == Qt::LeftButton && mbDragging) {
    mbDragging = false;
    AppendASelection(textCursor());
  }
  QTextBrowser::mouseReleaseEvent(e);
}

void ClickableTextBrowser::resizeEvent(QResizeEvent *event) {
  CHECK_FALSE_RETURN_VOID(event);
  QTextBrowser::resizeEvent(event);
  AdjustButtonPosition();
}

void ClickableTextBrowser::AppendASelection(const QTextCursor& cursor) {
  if (!cursor.hasSelection()) {
    return;  // ignore empty selection
  }
  static constexpr QColor selectionColor{0xB8, 0xE6, 0xB8}; // default color: 99D1FF
  static const QBrush selectionBrush{selectionColor};
  QTextEdit::ExtraSelection extra;
  extra.cursor = cursor;
  extra.format.setBackground(selectionBrush);
  mMultiSelections.append(extra);
  setExtraSelections(mMultiSelections);
}

void ClickableTextBrowser::ClearAllSelections() {
  mMultiSelections.clear();
  setExtraSelections(mMultiSelections);
}

void ClickableTextBrowser::SearchAndAppendParagraphOfResult(const QString& searchText) {
  QTextDocument* doc = document();
  QTextCursor cursor{doc};
  cursor.movePosition(QTextCursor::End);

  QString para;
  para.reserve(512);
  para += "<br/>";
  para += R"(<font size="+2">)";
  para += DetailBrowserHelper::GetSearchResultParagraphDisplay(searchText);
  para += "</font>";
  cursor.insertHtml(para);
}

QString ClickableTextBrowser::BuildMultiKeywordLikeCondition(const QStringList& keywords, bool& pNeedSearchDb) {
  pNeedSearchDb = false;

  QStringList conditions;
  conditions.reserve(keywords.size());

  QString searchText;
  searchText.reserve(20);
  for (const QString& keyword : keywords) {
    if (keyword.isEmpty()) {
      continue;
    }
    if (keyword.size() >= MIN_EACH_KEYWORD_LEN) {
      pNeedSearchDb = true;
    }
    searchText.clear();
    searchText += '%';
    searchText += keyword;
    searchText += '%';
    conditions.push_back(FdBasedDb::WHERE_NAME_CORE_TEMPLATE.arg(searchText));
  }
  if (conditions.isEmpty()) {
    return "1=1";
  }
  return conditions.join(" AND ");
}

#include <QRegularExpression>
QString& ClickableTextBrowser::UpdateImagesSizeInHtmlSrc(QString& htmlSrc, const QSize& newSize) {
  static const QRegularExpression widthFixedRepRegex("<img(.*?)width=\"(\\d{0,4})\"(.*?)>", QRegularExpression::CaseInsensitiveOption);
  static const QRegularExpression heightFixedRepRegex("<img(.*?)height=\"(\\d{0,4})\"(.*?)>", QRegularExpression::CaseInsensitiveOption);
  htmlSrc.replace(widthFixedRepRegex, QString(R"(<img\1width="%1"\3>)").arg(newSize.width()));
  htmlSrc.replace(heightFixedRepRegex, QString(R"(<img\1height="%1"\3>)").arg(newSize.height()));
  return htmlSrc;
}
