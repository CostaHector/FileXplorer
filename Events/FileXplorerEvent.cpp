#include "FileXplorerEvent.h"

#include "ArchiveFilesActions.h"
#include "DiskInfoTrendViewer.h"
#include "FileRenameRulerActions.h"
#include "FileOpActs.h"
#include "JsonUpdater.h"
#include "RenameActions.h"
#include "RightClickMenuActions.h"
#include "VideoMetaRecordNormalizer.h"
#include "ViewActions.h"
#include "FileLeafAction.h"
#include "ThumbnailActions.h"
#include "TSFilesMerger.h"
#include "ScenesListModel.h"

#include "Archiver.h"
#include "CustomStatusBar.h"
#include "MD5Window.h"
#include "NotificatorMacro.h"
#include "PropertiesWindow.h"
#include "DuplicatesImagesFinder.h"
#include "ViewsStackedWidget.h"
#include "ViewHelper.h"
#include "RenameWidget_LongPath.h"
#include "RenameWidget_ArrangeSection.h"
#include "RenameWidget_ConsecutiveFileNo.h"
#include "RenameWidget_ConvertBoldUnicodeCharset2Ascii.h"
#include "RenameWidget_Case.h"
#include "RenameWidget_Insert.h"
#include "RenameWidget_Numerize.h"
#include "RenameWidget_Replace.h"
#include "RenameWidget_SwapFileNames.h"
#include "RenameWidget_PrependParentFolderName.h"
#include "RenameWidget_Digit2Alpha.h"
#include "FileBatchOps.h"
#include "DuplicateVideosFinder.h"
#include "HarMgr.h"
#include "NfoXmlHelper.h"

#include "InputDialogHelper.h"
#include "ItemsUnpacker.h"
#include "ArchiveFiles.h"
#include "ItemsPacker.h"
#include "CopyStringListToClipboard.h"
#include "LowResImgsRemover.h"
#include "FilesNameBatchStandardizer.h"
#include "PlayVideo.h"
#include "ViewTypeTool.h"
#include "VideoStoryboard.h"

#include "MultiPar2Actions.h"
#include "MultiParTools.h"
#include "MultiParDialog.h"

#include "PopupWidgetManager.h"
#include "FileTool.h"
#include "MemoryKey.h"
#include "BehaviorKey.h"
#include "Configuration.h"
#include "UndoRedo.h"
#include "ComplexOperation.h"
#include "CreateFileFolderHelper.h"
#include "JsonRenameRegex.h"
#include "RelatedHelper.h"
#include "TagsHelper.h"
#include "JsonHelper.h"
#include "RowHeightRegistry.h"

#include "ImageTool.h"
#include "ShadowRenamer.h"
#include "ShadowRenamerActions.h"
#include "StagingStatisticsDialog.h"
#include "SystemPath.h"


#include <QApplication>
#include <QInputDialog>
#include <QMessageBox>
#include <QProcess>
#include <QUrl>
#include <QDesktopServices>
#include <QFontDialog>

using namespace ViewTypeTool;

FileXplorerEvent::FileXplorerEvent(ViewsStackedWidget* view)
  : QObject{view} { //
  CHECK_NULLPTR_RETURN_VOID(view)
  CHECK_NULLPTR_RETURN_VOID(view->m_fsModel)
  CHECK_NULLPTR_RETURN_VOID(CustomStatusBar::GInstance())
  _contentPane = view;
  _fileSysModel = view->m_fsModel;
  _logger = CustomStatusBar::GInstance();

  m_clipboard = QApplication::clipboard();
}

bool FileXplorerEvent::on_NewTextFile() { // not effect by selection;
  if (!__CanNewItem()) {
    return false;
  }
  QString createIn{_contentPane->getRootPath()};
  QString textAbsPath;
  bool ret = CreateFileFolderHelper::NewPlainTextFile(createIn, &textAbsPath);
  if (!ret) {
    return false;
  }
  __FocusNewItem(textAbsPath);
  return ret;
}

bool FileXplorerEvent::on_NewJsonFile() {
  if (!__CanNewItem()) {
    return false;
  }
  const QString& createIn = _fileSysModel->rootPath();
  const QStringList& basedOnFileNames = FsmSelectedItems();
  return CreateFileFolderHelper::NewJsonFile(createIn, basedOnFileNames) >= 0;
}

bool FileXplorerEvent::on_NewFolder() { // not effect by selection;
  if (!__CanNewItem()) {
    return false;
  }
  const QString createIn{_fileSysModel->rootPath()};
  QString folderAbsPath;
  bool ret = CreateFileFolderHelper::NewFolder(createIn, &folderAbsPath);
  if (!ret) {
    return false;
  }
  __FocusNewItem(folderAbsPath);
  return true;
}

bool FileXplorerEvent::on_BatchNewFilesOrFolders(bool isFolder) {
  if (!__CanNewItem()) {
    return false;
  }

  QString title{"Create Batch "};
  title += (isFolder ? "Folders" : "Files");
  const QString folderDefName{getConfig(BehaviorKey::BATCH_FOLDERS_NAME_PATTERN).toString()};
  const QString fileDefName{getConfig(BehaviorKey::BATCH_FILES_NAME_PATTERN).toString()};
  const QString defNamePattern{isFolder ? folderDefName : fileDefName};
  const QString userInputRule = QInputDialog::getText(_contentPane, title, "Rule Pattern: C-style Format String$StartIndex$EndIndex", QLineEdit::Normal, defNamePattern);
  const QStringList& userInputLst = userInputRule.split('$');
  if (userInputLst.size() != 3) {
    LOG_WARN_P("[Error] Invalid Rule pattern", "Rule pattern[%s] should contains 3 parts seperated by '$', but there are %d parts", qPrintable(userInputRule), userInputLst.size());
    return false;
  }
  const QString& namePattern = userInputLst[0];
  const int startIndex = userInputLst[1].toInt();
  const int endIndex = userInputLst[2].toInt();
  setConfig(isFolder ? BehaviorKey::BATCH_FOLDERS_NAME_PATTERN : BehaviorKey::BATCH_FILES_NAME_PATTERN, userInputRule);
  const QString createIn{_fileSysModel->rootPath()};
  return CreateFileFolderHelper::NewItems(createIn, namePattern, startIndex, endIndex, isFolder);
}

bool FileXplorerEvent::on_CreateDvdInfoRecursively() {
  if (!__CanNewItem()) {
    return false;
  }
  const QString createIn{_fileSysModel->rootPath()};
  const int ret = InputDialogHelper::YesNoCancelBox(
      QMessageBox::Icon::NoIcon, QIcon(":img/NEW_DVD_INFO"),
      "Create DVD Metadata", "Do you want to overwrite existing .dvd files under?",
      createIn, "", "Override", "No Override");

  bool bOverrideWhenExist{false};
  switch (ret) {
    case QMessageBox::Yes:
      bOverrideWhenExist = true;
      break;
    case QMessageBox::No:
      bOverrideWhenExist = false;
      break;
    case QMessageBox::Cancel:
      LOG_INFO_NP("Skip", "User canceled creation of DVD info");
      return true;
    default:
      return false;
  }

  int succeedCnt = CreateFileFolderHelper::GenerateDvdFileRecursively(createIn, bOverrideWhenExist);
  LOG_OE_P(succeedCnt >= 0, "Create dvd meta", "%d .dvd file under path:%s created ok", succeedCnt, qPrintable(createIn));
  return succeedCnt >= 0;
}

bool FileXplorerEvent::on_createJsonFromNfoXmlFile() {
  if (!__CanNewItem()) {
    return false;
  }
  QStringList fileFullPaths = FsmSelectedItems();
  if (fileFullPaths.isEmpty()) {
    LOG_INFO_NP("Skipped", "No items selected; please select NFO XML files first");
    return true;
  }
  const int succeedCnt = NfoXmlHelper::GenerateJsonsFromNfoXMLs(fileFullPaths);
  LOG_OE_P(succeedCnt >= 0, "Generate JSON from NFO XML",
           "Generated %d JSON file(s) out of %d selected NFO XML(s)",
           succeedCnt, fileFullPaths.size());
  return succeedCnt > 0;
}

bool FileXplorerEvent::on_normalizeVideoMetaRecordFile() {
  if (!__CanNewItem()) {
    return false;
  }
  QStringList fileFullPaths = FsmSelectedItems();
  // 修复逻辑：必须恰好选中1个，且该文件后缀是txt
  if (fileFullPaths.size() != 1 || !fileFullPaths.front().endsWith(".txt", Qt::CaseInsensitive)) {
    LOG_INFO_NP("Skipped", "Requires exactly one .txt metadata record file to be selected");
    return true;
  }
  const QString rawFileFullPath{fileFullPaths.front()};

  VideoMetaRecordNormalizer vmrn;
  bool bReadOk{false};
  const QString rawContentLF = FileTool::StringTextReader(rawFileFullPath, &bReadOk);
  const std::pair<int, QByteArray> pr = vmrn.NormalizeAFile(rawContentLF.toUtf8());
  if (pr.first != 0) {
    LOG_ERR_P("Normalize video meta record file", "failed count: %d", pr.first);
    return false;
  }
  const QString outputFullPath = VideoMetaRecordNormalizer::GetNormlizedFileFullPath(rawFileFullPath);
  if (!FileTool::ByteArrayBinaryWriter(outputFullPath, pr.second)) {
    LOG_ERR_NP("Write file failed", outputFullPath);
    return false;
  }

  LOG_OK_P("Normalize succeed", "from: %s\n->\n%s", qPrintable(rawFileFullPath), qPrintable(outputFullPath));
  return true;
}

bool FileXplorerEvent::on_mergeTextFileContentIntoJsonDetailField() {
  if (!__CanNewItem()) {
    return false;
  }
  QStringList fileFullPaths = FsmSelectedItems();
  if (fileFullPaths.isEmpty()) {
    LOG_INFO_NP("Skipped", "No items selected; please select txt files first");
    return true;
  }
  int jsonUpdatedCnt = JsonUpdater::MergeTextFileContentIntoJsonDetailField(fileFullPaths);
  LOG_OE_P(jsonUpdatedCnt >= 0, "Merge text contents into json",
           "%d JSON file(s) detail filed updated in %d selected file(s)",
           jsonUpdatedCnt, fileFullPaths.size());
  return jsonUpdatedCnt >= 0;
}

bool FileXplorerEvent::on_CreateVideoStoryBoard(int dimensionX, int dimensionY, int widthPx, bool skipIfExist) {
  if (!__CanNewItem()) {
    return false;
  }
  const QStringList& selectedFiles = FsmSelectedItems();
  if (selectedFiles.isEmpty()) {
    LOG_INFO_NP("Skip nothing selected", "selected some video(s) first");
    return true;
  }
  VideoStoryboard tp{skipIfExist};
  const int cnt = tp.Create(selectedFiles, dimensionX, dimensionY, widthPx, true);
  if (cnt <= 0) {
    LOG_ERR_NP("Create thumbnail failed", "see details in log");
    return false;
  }
  LOG_OK_P("Create thumbnail(s) for video(s) succeed", "count: %d", cnt);
  return true;
}

bool FileXplorerEvent::on_AutoRenameVideoSourceFrames(bool skipIfExist) {
  const QString rootPath = _contentPane->getRootPath();
  VideoStoryboard tp{skipIfExist};
  bool renameResult = tp.AutoRenameVideoSourceFrame(rootPath);
  LOG_OE_NP(renameResult, "Auto rename video source frames under path", rootPath);
  return true;
}

bool FileXplorerEvent::on_AutoRenameVideoStoryboards(bool skipIfExist) {
  const QString rootPath = _contentPane->getRootPath();
  VideoStoryboard tp{skipIfExist};
  bool renameResult = tp.AutoRenameVideoStoryboards(rootPath);
  LOG_OE_NP(renameResult, "Auto rename video storyboard under path", rootPath);
  return true;
}

bool FileXplorerEvent::on_CreateThumbnailForAPath(bool skipIfExist) {
  if (!__CanNewItem()) {
    LOG_INFO_NP("Abort", "Cannot new item here");
    return false;
  }
  const QString currentPath = _fileSysModel->rootPath();
  const int thumnailCreatedCnt = ImageTool::CreateThumbnailForAllDirectFoldersUnder(currentPath, skipIfExist);
  LOG_OK_P("[Ok] Create", "%d thumbnail(s) from path[%s]", thumnailCreatedCnt, qPrintable(currentPath));
  return thumnailCreatedCnt >= 0;
}

bool FileXplorerEvent::on_ExtractImagesFromThumbnail(int beg, int end, bool skipIfExist) {
  if (!__CanNewItem()) {
    return false;
  }
  const QString currentPath = _fileSysModel->rootPath();

  const bool bSkipProceed{PathTool::isPathAtShallowDepth(currentPath)
                          && !InputDialogHelper::YesOrCancelBox(QMessageBox::Icon::Question,
                                                                QIcon{":img/THUMBNAIL_EXTRACTOR_B_E"},
                                                                "Extract images out of thumbnail Confirm (lag may cause)?",
                                                                QString("All images(s) under [%1] will be extract out!").arg(currentPath),
                                                                "", "")};
  if (bSkipProceed) {
    LOG_INFO_NP("[Skip] User cancel", "will not extract images out of thumbnail");
    return true;
  }
  VideoStoryboard tp{skipIfExist};
  int extractedOutCnt = tp.ExtractFrames(currentPath, beg, end);
  if (!tp.mErrImg.isEmpty()) {
    LOG_INFO_P("Extract Failed", "%d images, as follows:\n%s", extractedOutCnt, qPrintable(tp.mErrImg.join('\n')));
    return false;
  }
  if (extractedOutCnt == 0) {
    LOG_OK_NP("Nothing need extracted out", currentPath);
  } else {
    LOG_OK_P("[Ok] Extract", "%d image(s) from path[%s]", extractedOutCnt, qPrintable(currentPath));
  }
  return true;
}

bool FileXplorerEvent::on_GrabFramesFromVideos(int startPositionSecond, int intervalSecond, int framesCount, bool bSkipIfExist) {
  if (!__CanNewItem()) {
    return false;
  }
  const QStringList mixedFiles = FsmSelectedItems();
  QStringList videoFiles;
  videoFiles.reserve(mixedFiles.size());
  for (const QString& filePath : mixedFiles) {
    if (!TYPE_FILTER::isDotExtVideo(PathTool::GetDotFileExtension(filePath))) {
      continue;
    }
    videoFiles.push_back(filePath);
  }
  if (videoFiles.isEmpty()) {
    LOG_INFO_NP("Skip grab frames", "No video selected");
    return true;
  }
  const int cnt = ImageTool::GrabFramesFromVideos(videoFiles, startPositionSecond, intervalSecond, framesCount, bSkipIfExist);
  LOG_OK_P("Grab frames", "%d videos frame grabbed", cnt);
  return true;
}

bool FileXplorerEvent::on_createFilePar2(int rateOfRedundancy) {
  auto vt = _contentPane->GetVt();
  if (!ViewTypeTool::IsCreatePar2Avail(vt)) {
    LOG_INFO_NP("[Abort] Current view not support Create Par2", ViewTypeTool::c_str(vt));
    return false;
  }
  const QStringList mixedFiles = _contentPane->getFileFullPaths();
  if (mixedFiles.isEmpty()) {
    LOG_INFO_NP("[Skip] No selection", "Select some items first");
    return false;
  }
  bool bSucceed{false}, crtCnt{0};
  std::tie(bSucceed, crtCnt) = MultiParTools::CreatePar2(mixedFiles, rateOfRedundancy);
  LOG_OE_P(bSucceed, "Create par2", "%d par2 file(redundancy: %d) for %d selection(s) ok", crtCnt, rateOfRedundancy, mixedFiles.size());
  return bSucceed;
}

bool FileXplorerEvent::on_createFilePar2Automatic() {
  auto vt = _contentPane->GetVt();
  if (!ViewTypeTool::IsCreatePar2Avail(vt)) {
    LOG_INFO_NP("[Abort] Current view not support Create Par2", ViewTypeTool::c_str(vt));
    return false;
  }
  const QStringList mixedFiles = _contentPane->getFileFullPaths();
  if (mixedFiles.isEmpty()) {
    LOG_INFO_NP("[Skip] No selection", "Select some items first");
    return false;
  }
  bool bSucceed{false}, crtCnt{0};
  std::tie(bSucceed, crtCnt) = MultiParTools::CreatePar2Automatic(mixedFiles);
  LOG_OE_P(bSucceed, "Create par2", "%d par2 file for %d selection(s) ok", crtCnt, mixedFiles.size());
  return bSucceed;
}

bool FileXplorerEvent::on_verifyFileByPar2() {
  if (!__CanNewItem()) {
    return false;
  }
  const QStringList mixedFiles = FsmSelectedItems();
  if (mixedFiles.isEmpty()) {
    LOG_INFO_NP("[Skip] No selection", "Select some items first");
    return false;
  }
  using namespace MultiParTools;
  std::pair<bool, ParVerifyInfomationList> bSucceed2VryInfo = VerifyFiles(mixedFiles);
  LOG_OE_P(bSucceed2VryInfo.first, //
           "Verify result",
           "%d in %d selection(s) verified ok", //
           bSucceed2VryInfo.second.size(),
           mixedFiles.size());
  if (!bSucceed2VryInfo.second.isEmpty()) {
    MultiParDialog dlg{std::move(bSucceed2VryInfo.second)};
    dlg.exec();
  }
  return bSucceed2VryInfo.first;
}

int FileXplorerEvent::onAddRemoveTags(const QString& tags, bool bCheckOrUncheck) {
  if (_contentPane->GetVt() == ViewTypeTool::ViewType::JSON) {
    return _contentPane->m_jsonTableView->onAddRemoveTags(tags, bCheckOrUncheck);
  }
  const QStringList& paths = _contentPane->getFileFullPaths(SelectionUsage::RELATED_JSON_ONLY);
  if (paths.isEmpty()) {
    LOG_INFO_NP("[Skip] No selection", "Select some items first");
    return false; // selection some row first
  }
  int cnt{0};
  QStringList tagsList = tags.split(JsonHelper::ELEMENT_JOINER, Qt::SplitBehaviorFlags::SkipEmptyParts);
  QSet<QString> jsonPaths = RelatedHelper::GetRelatedJsonAbsPaths(paths);
  for (const QString& jsonPath: jsonPaths) {
    cnt += JsonHelper::AddRemoveTagsIntoJsonFieldValue(jsonPath, tagsList, bCheckOrUncheck);
  }
  LOG_OK_P("Add/Remove Tags", "[op=%d] %d/%d json(s) affected", bCheckOrUncheck, cnt, jsonPaths.size());
  return cnt > 0;
}

QStringList FileXplorerEvent::FsmSelectedItems() const { // for file-systemmodel only
  ViewTypeTool::ViewType vt = _contentPane->GetVt();
  if (!ViewTypeTool::isFSView(vt)) {
    return {};
  }
  const QModelIndexList& inds = _contentPane->GetCurView()->selectionModel()->selectedRows();
  QStringList filePaths;
  filePaths.reserve(inds.size());
  for (const QModelIndex& ind : inds) {
    filePaths.push_back(_fileSysModel->filePath(ind));
  }
  return filePaths;
}

bool FileXplorerEvent::on_searchKeywordUsingSystemApp(bool usingEverything) const {
  ViewTypeTool::ViewType vt = _contentPane->GetVt();
  if (!ViewTypeTool::IsChromeSearchAvail(vt)) {
    LOG_WARN_NP("Current View type not support search keyword", ViewTypeTool::c_str(vt));
    return false;
  }
  QString absFilePath = _contentPane->getCurFileFullPath();
  QString noExtAbsFilePath = PathTool::GetFileNameExtRemoved(absFilePath);
  QString imgFileAbsPathGuess = QDir::toNativeSeparators(noExtAbsFilePath) + ' ';
  m_clipboard->setText(imgFileAbsPathGuess, QClipboard::Mode::Clipboard);
  QString fileBaseName = PathTool::GetBaseName(absFilePath);
  QString forSearch = fileBaseName.replace(JSON_RENAME_REGEX::INVALID_GOOGLE_SEARCH_LETTER, " ");

  if (usingEverything) {
    // C:\Program Files\Everything\Everything.exe -s "forSearch";
    const QString everythingExePath{R"(C:\Program Files\Everything\Everything.exe)"};
    if (!QFile::exists(everythingExePath)) {
      LOG_WARN_NP("Everthing.exe not found", everythingExePath);
      return false;
    }
    QProcess proc;
    QStringList args;
    args << "-s" << forSearch;
    proc.startDetached(everythingExePath, args);
    return proc.waitForStarted(100);
  } else {
    // use google by default
    QString url;
    if (!forSearch.isEmpty()) {
      static const QString HTML_URL_TEMPLATE{"https://www.google.com/search?&q=%1&udm=2"};
      static const QString HTML_URL_TEMPLATE_YANDEX{"https://yandex.ru/images/search?text=%1"};
      url = HTML_URL_TEMPLATE.arg(forSearch);
    } else {
      url = "https://www.google.com/";
    }
    if (!QDesktopServices::openUrl(QUrl{url})) {
      LOG_WARN_NP("[Failed] Cannot open URL in default browser:", url);
      return false;
    }
    LOG_OK_NP("[Ok] opened URL in default browser:", url);
  }

  return true;
}

bool FileXplorerEvent::on_calcMD5() const {
  if (!_contentPane->IsCurFSView()) {
    LOG_INFO_NP("Current View type not support MD5 Calculator", _contentPane->GetCurViewName());
    return true;
  }
  auto* md5W = new MD5Window{this->_contentPane};
  const QStringList& items = FsmSelectedItems();
  const int filesCnt = md5W->operator()(items);
  md5W->show();
  LOG_D("%d md5(s) calculate.", filesCnt);
  return true;
}

bool FileXplorerEvent::on_properties() const {
  PropertiesWindow* pW = nullptr;
  auto vt = _contentPane->GetVt();
  if (ViewTypeTool::isFSView(vt)) {
    const QStringList& items = FsmSelectedItems();
    pW = new PropertiesWindow(this->_contentPane);
    pW->show();
    pW->operator()(items);
    return true;
  } else if (ViewTypeTool::IsMatch(vt, (int) ViewTypeMask::MOVIE)) {
    pW = new PropertiesWindow(this->_contentPane);
    pW->show();
    const QList<qint64>& fileSizes{_contentPane->m_movieView->GetSelectionFileSizes()};
    const QList<int>& videoDurations{_contentPane->m_movieView->GetSelectionDurations()};
    pW->operator()(fileSizes, videoDurations);
    return true;
  }
  LOG_INFO_NP("Current View type not support Properties", ViewTypeTool::c_str(vt));
  return false;
}

void FileXplorerEvent::subsribeCompress() {
  connect(g_AchiveFilesActions().COMPRESSED_HERE, &QAction::triggered, this, &FileXplorerEvent::on_compress);
  connect(g_AchiveFilesActions().DECOMPRESSED_HERE, &QAction::triggered, this, &FileXplorerEvent::on_deCompress);
  connect(g_AchiveFilesActions().COMPRESSED_IMAGES, &QAction::triggered, this, &FileXplorerEvent::on_compressImgsByGroup);

  m_archivePreview = new (std::nothrow) PopupWidgetManager<Archiver>{g_AchiveFilesActions().ARCHIVE_PREVIEW, _contentPane};
  connect(g_AchiveFilesActions().ARCHIVE_PREVIEW, &QAction::toggled, this, &FileXplorerEvent::on_archivePreview);
}

void FileXplorerEvent::subscribeThumbnailActions() {
  auto& ins = ThumbnailActions::GetInst();
  connect(&ins, &ThumbnailActions::crtVideoStoryBoard, this, &FileXplorerEvent::on_CreateVideoStoryBoard);
  connect(&ins, &ThumbnailActions::extractImages, this, &FileXplorerEvent::on_ExtractImagesFromThumbnail);
  connect(&ins, &ThumbnailActions::grabFrames, this, &FileXplorerEvent::on_GrabFramesFromVideos);

  connect(ins._AUTO_RENAME_VIDEO_SOURCE_FRAMES, &QAction::triggered, this, [this, &ins]() {
    const bool bSkipExist = ins.isSkipIfAlreadyExist();
    on_AutoRenameVideoSourceFrames(bSkipExist);
  });
  connect(ins._AUTO_RENAME_VIDEO_STORYBOARDS, &QAction::triggered, this, [this, &ins]() {
    const bool bSkipExist = ins.isSkipIfAlreadyExist();
    on_AutoRenameVideoStoryboards(bSkipExist);
  });

  connect(ins._CREATE_THUMBNAIL_FOR_FOLDER, &QAction::triggered, this, [this, &ins]() {
    const bool bSkipExist = ins.isSkipIfAlreadyExist();
    on_CreateThumbnailForAPath(bSkipExist);
  });
}

void FileXplorerEvent::subscribeMultiPar() {
  MultiPar2Actions& inst = MultiPar2Actions::GetInst();
  connect(&inst, &MultiPar2Actions::createPar2Req, this, &FileXplorerEvent::on_createFilePar2);
  connect(inst._CREATE_PAR2_FILES_AUTOMATIC, &QAction::triggered, this, &FileXplorerEvent::on_createFilePar2Automatic);
  connect(inst._VERIFY_IF_NEED_RECOVERY, &QAction::triggered, this, &FileXplorerEvent::on_verifyFileByPar2);
}

void FileXplorerEvent::subscribe() {
  subsribeCompress();
  subscribeThumbnailActions();
  subscribeMultiPar();

  {
    auto& fileOpInst = FileOpActs::GetInst();
    connect(fileOpInst.NEW_FOLDER, &QAction::triggered, this, &FileXplorerEvent::on_NewFolder);
    connect(fileOpInst.NEW_TEXT_FILE, &QAction::triggered, this, &FileXplorerEvent::on_NewTextFile);
    connect(fileOpInst.NEW_JSON_FILE, &QAction::triggered, this, &FileXplorerEvent::on_NewJsonFile);
    connect(fileOpInst.BATCH_NEW_FILES, &QAction::triggered, this, [this]() { FileXplorerEvent::on_BatchNewFilesOrFolders(false); });
    connect(fileOpInst.BATCH_NEW_FOLDERS, &QAction::triggered, this, [this]() { FileXplorerEvent::on_BatchNewFilesOrFolders(true); });
    connect(fileOpInst.NEW_DVD_INFO, &QAction::triggered, this, &FileXplorerEvent::on_CreateDvdInfoRecursively);

    connect(fileOpInst.m_createJsonFromNfoXmlAct, &QAction::triggered, this, &FileXplorerEvent::on_createJsonFromNfoXmlFile);
    connect(fileOpInst.m_normalizeVideoMetaRecordFileAct, &QAction::triggered, this, &FileXplorerEvent::on_normalizeVideoMetaRecordFile);
    connect(fileOpInst.m_mergeTextFileContentIntoJsonDetailFieldAct, &QAction::triggered, this, &FileXplorerEvent::on_mergeTextFileContentIntoJsonDetailField);

    connect(fileOpInst._REVEAL_IN_EXPLORER, &QAction::triggered, this, &FileXplorerEvent::on_revealInExplorer);
    connect(fileOpInst._OPEN_IN_TERMINAL, &QAction::triggered, this, &FileXplorerEvent::on_OpenInTerminal);

    connect(fileOpInst.UNDO_OPERATION, &QAction::triggered, this, &UndoRedo::on_Undo);
    connect(fileOpInst.REDO_OPERATION, &QAction::triggered, this, &UndoRedo::on_Redo);

    connect(fileOpInst.COPY_FULL_PATH, &QAction::triggered, _contentPane, [this]() { CopyStringListToClipboard::PathStringListCopy(_contentPane->getFileFullPaths(), "absolute-file-path"); });
    connect(fileOpInst.COPY_PATH, &QAction::triggered, _contentPane, [this]() { CopyStringListToClipboard::PathStringListCopy(_contentPane->getModelRootPath(), "absolute-path"); });
    connect(fileOpInst.COPY_NAME, &QAction::triggered, _contentPane, [this]() { CopyStringListToClipboard::PathStringListCopy(_contentPane->getFileNamesRelativeToRootPath(), "file-name"); });
    connect(fileOpInst.COPY_RECORDS, &QAction::triggered, _contentPane, [this]() { CopyStringListToClipboard::PathStringListCopy(_contentPane->getFullRecords(), "full-record"); });

    connect(fileOpInst.MOVE_TO_TRASHBIN, &QAction::triggered, this, &FileXplorerEvent::on_moveToTrashBin);
    connect(fileOpInst.DELETE_PERMANENTLY, &QAction::triggered, this, &FileXplorerEvent::on_deletePermanently);

    connect(fileOpInst.MERGE, &QAction::triggered, this, [this]() { on_Merge(false); });
    connect(fileOpInst.MERGE_REVERSE, &QAction::triggered, this, [this]() { on_Merge(true); });
    connect(fileOpInst._TS_FILES_MERGE, &QAction::triggered, this, &FileXplorerEvent::on_TsFilesMerge);

    connect(fileOpInst._MOVE_TO, &QAction::triggered, this, [this]() { this->on_MoveTo(); });
    connect(fileOpInst._COPY_TO, &QAction::triggered, this, [this]() { this->on_CopyTo(); });

    connect(fileOpInst.MOVE_TO_PATH_HISTORY, &QActionGroup::triggered, this, [this](const QAction* const act) { on_MoveTo(act->text()); });
    connect(fileOpInst.COPY_TO_PATH_HISTORY, &QActionGroup::triggered, this, [this](const QAction* const act) { on_CopyTo(act->text()); });

    connect(fileOpInst.CUT, &QAction::triggered, this, &FileXplorerEvent::on_Cut);
    connect(fileOpInst.COPY, &QAction::triggered, this, &FileXplorerEvent::on_Copy);
    connect(fileOpInst.PASTE, &QAction::triggered, this, &FileXplorerEvent::on_Paste);

    connect(fileOpInst._PACK_FOLDERS, &QAction::triggered, this, &FileXplorerEvent::on_FileClassify);
    connect(fileOpInst._UNPACK_FOLDERS, &QAction::triggered, this, &FileXplorerEvent::on_FileUnclassify);
    connect(fileOpInst._LOW_RESOLUTION_IMGS_RMV, &QAction::triggered, this, &FileXplorerEvent::on_RemoveDuplicateImages);
    connect(fileOpInst._RMV_01_FILE_FOLDER, &QAction::triggered, this, [this]() {
      ZeroOrOneItemFolderProc rfr;
      FileXplorerEvent::on_RemoveRedundantItem(rfr);
    });
    connect(fileOpInst._RMV_EMPTY_FOLDER, &QAction::triggered, this, [this]() {
      EmptyFolderRmv efr;
      FileXplorerEvent::on_RemoveRedundantItem(efr);
    });
    connect(fileOpInst._RMV_FOLDER_BY_KEYWORD, &QAction::triggered, this, &FileXplorerEvent::on_RMV_FOLDER_BY_KEYWORD);

    m_duplicateVideosFinder = new (std::nothrow) PopupWidgetManager<DuplicateVideosFinder>{fileOpInst._DUPLICATE_VIDEOS_FINDER, _contentPane};
    CHECK_NULLPTR_RETURN_VOID(m_duplicateVideosFinder);

    m_redundantImageFinder = new (std::nothrow) PopupWidgetManager<DuplicatesImagesFinder>{fileOpInst._DUPLICATE_IMAGES_FINDER, _contentPane};
    CHECK_NULLPTR_RETURN_VOID(m_redundantImageFinder);
    connect(fileOpInst._DUPLICATE_IMAGES_FINDER, &QAction::toggled, this, &FileXplorerEvent::on_RedunImageFinder);

    connect(fileOpInst.SELECT_ALL, &QAction::triggered, this, &FileXplorerEvent::on_SelectAll);
    connect(fileOpInst.SELECT_NONE, &QAction::triggered, this, &FileXplorerEvent::on_SelectNone);
    connect(fileOpInst.SELECT_INVERT, &QAction::triggered, this, &FileXplorerEvent::on_SelectInvert);

    connect(fileOpInst._LONG_PATH_FINDER, &QAction::triggered, this, [this]() -> void {
      RenameWidget_LongPath pToLongPath;
      on_Rename(pToLongPath);
    });
  }

  {
    auto& inst = FileLeafActions::GetInst();
    connect(inst._DISK_INFO_TREND_VIEWER, &QAction::triggered, this, &FileXplorerEvent::on_ShowDiskInfoTrendViewer);
  }

  {
    auto& rulerInst = g_NameRulerActions();
    connect(rulerInst._NAME_RULER, &QAction::triggered, this, &FileXplorerEvent::on_NameStandardize);
  }

  {
    auto& rightClickMenuInst = g_rightClickActions();
    connect(rightClickMenuInst._SEARCH_IN_NET_EXPLORER, &QAction::triggered, this, [this](){ on_searchKeywordUsingSystemApp(false); });
    connect(rightClickMenuInst._SEARCH_IN_EVERYTHING, &QAction::triggered, this, [this](){ on_searchKeywordUsingSystemApp(true); });
    connect(rightClickMenuInst._CALC_MD5_ACT, &QAction::triggered, this, &FileXplorerEvent::on_calcMD5);
    connect(rightClickMenuInst._PROPERTIES, &QAction::triggered, this, &FileXplorerEvent::on_properties);
    connect(rightClickMenuInst._FORCE_REFRESH_FILESYSTEMMODEL, &QAction::triggered, this, &FileXplorerEvent::on_forceRefreshFileSystemModel);
  }

  {
    auto& renameInst = g_renameAg();
    connect(renameInst._NUMERIZER, &QAction::triggered, this, [this]() -> void {
      RenameWidget_Numerize pNumerize;
      on_Rename(pNumerize);
    });
    connect(renameInst._SECTIONS_ARRANGE, &QAction::triggered, this, [this]() -> void {
      RenameWidget_ArrangeSection pArrange;
      on_Rename(pArrange);
    });
    connect(renameInst._REVERSE_NAMES_LIST, &QAction::triggered, this, [this]() -> void {
      RenameWidget_SwapFileNames pReverse;
      on_Rename(pReverse);
    });
    connect(renameInst._CASE_NAME, &QAction::triggered, this, [this]() -> void {
      RenameWidget_Case pCase;
      on_Rename(pCase);
    });
    connect(renameInst._STR_INSERTER, &QAction::triggered, this, [this]() -> void {
      RenameWidget_Insert pInsert;
      on_Rename(pInsert);
    });
    connect(renameInst._STR_DELETER, &QAction::triggered, this, [this]() -> void {
      RenameWidget_Delete pDelete;
      on_Rename(pDelete);
    });
    connect(renameInst._STR_REPLACER, &QAction::triggered, this, [this]() -> void {
      RenameWidget_Replace pReplacer;
      on_Rename(pReplacer);
    });
    connect(renameInst._CONTINUOUS_NUMBERING, &QAction::triggered, this, [this]() -> void {
      RenameWidget_ConsecutiveFileNo pNoConsecutive;
      on_Rename(pNoConsecutive);
    });
    connect(renameInst._CONVERT_UNICODE_TO_ASCII, &QAction::triggered, this, [this]() -> void {
      RenameWidget_ConvertBoldUnicodeCharset2Ascii pToAscii;
      on_Rename(pToAscii);
    });
    connect(renameInst._PREPEND_PARENT_FOLDER_NAMES, &QAction::triggered, this, [this]() -> void {
      RenameWidget_PrependParentFolderName pPrependName;
      on_Rename(pPrependName);
    });
    connect(renameInst._DIGIT_CHAR_REPLACE_TO_ALPHA, &QAction::triggered, this, [this]() -> void {
      RenameWidget_Digit2Alpha pDigitReplacedByAlpha;
      on_Rename(pDigitReplacedByAlpha);
    });
  }

  {
    auto& viewInst = ViewActions::GetInst();
    connect(viewInst._HAR_VIEW, &QAction::triggered, this, &FileXplorerEvent::on_HarView);
    connect(viewInst._SYS_VIDEO_PLAYERS, &QAction::triggered, this, &FileXplorerEvent::on_PlayVideo);
    connect(viewInst._ROW_HEIGHT, &QAction::triggered, this, &FileXplorerEvent::on_RowHeightChanged);
  }

  connect(&TagsHelper::GetInst(), &TagsHelper::reqAddRmvTags, this, &FileXplorerEvent::onAddRemoveTags);

  {
    auto& inst = ShadowRenamerActions::GetInst();
    connect(inst.CREATE_STAGING_FILES, &QAction::triggered, this, &FileXplorerEvent::on_shadowRenamerActionsCreate);
    connect(inst.SYNC_STAGING_TO_VIDEO, &QAction::triggered, this, &FileXplorerEvent::on_shadowRenamerActionsSyncBack);
    connect(inst.SHOW_STAGING_STATISTICS, &QAction::triggered, this, &FileXplorerEvent::on_shadowRenamerActionsShadowPath);
    connect(inst.RECYCLE_SYNCED_STAGING_FILE, &QAction::triggered, this, &FileXplorerEvent::on_shadowRenamerActionsShadowPath);
    connect(inst.RECYCLE_NO_NEED_SYNC_FILE, &QAction::triggered, this, &FileXplorerEvent::on_shadowRenamerActionsShadowPath);
  }
}

class ScopedFileSysModelRefresh {
public:
  ScopedFileSysModelRefresh(QFileSystemModel* fsm, const QString& rootPath, bool need) : mFsm(need ? fsm : nullptr), mRootPath(rootPath) {
    if (mFsm != nullptr) {
      mBlocker = new QSignalBlocker(mFsm);
    }
  }

  // 取消重命名时调用： 只解除阻塞，不切路径刷新
  void disable() {
    mDisabled = true;
  }

  ~ScopedFileSysModelRefresh() {
    if (mBlocker != nullptr) {
      delete mBlocker;
      mBlocker = nullptr;
    }

    if (mFsm == nullptr || mDisabled) {
      return;
    }

    // 解阻后主动刷新一次最终结果
    mFsm->setRootPath("");
    mFsm->setRootPath(mRootPath);
  }

private:
  QFileSystemModel* mFsm{nullptr};
  QString mRootPath;
  QSignalBlocker* mBlocker{nullptr};
  bool mDisabled{false};
};

void FileXplorerEvent::on_Rename(AdvanceRenamer& renameWid) {
  ViewTypeTool::ViewType vt = _contentPane->GetVt();
  if (!ViewTypeTool::IsRenameMoveRecycleAvail(vt)) {
    LOG_WARN_NP("[Abort] Current view not support rename", _contentPane->GetCurViewName());
    return;
  }
  const QString& currentPath{_contentPane->getRootPath()};
  if (PathTool::isLinuxRootOrWinEmpty(currentPath)) {
    LOG_WARN_NP("[Abort] Path root or empty", currentPath);
    return;
  }

  const QStringList& preNames = _contentPane->getFileNamesRelativeToRootPath();
  if (preNames.isEmpty()) {
    LOG_WARN_NP("[Skip] Nothing selected", "return");
    return;
  }
  FileBatchOps::prepareRenameDialog(renameWid, currentPath, preNames);

  const bool needRefreshGuard {ViewTypeTool::isFSView(vt) && (preNames.size() > 100 || renameWid.isCaseChangedOnly())};
  ScopedFileSysModelRefresh guard{_fileSysModel, currentPath, needRefreshGuard};

  const FileBatchOps::OpStatus r = FileBatchOps::execRenameDialog(renameWid);
  if (r == FileBatchOps::OpStatus::SKIP) {
    LOG_INFO_P("[Cancel] rename", "User cancel rename %d item(s)", preNames.size());
    guard.disable();
  }
}

bool FileXplorerEvent::__CanNewItem() const {
  if (!_contentPane->IsCurFSView()) {
    LOG_INFO_P("Reject New", "view name[%s]", _contentPane->GetCurViewName());
    return false;
  }
  if (PathTool::isLinuxRootOrWinEmpty(_fileSysModel->rootPath())) {
    LOG_INFO_P("Reject New", "Don't create item under path[%s]", qPrintable(_fileSysModel->rootPath()));
    return false;
  }
  return true;
}

bool FileXplorerEvent::__FocusNewItem(const QString& itemPath) {
  if (!_contentPane->IsCurFSView()) {
    return false;
  }
  auto* view = _contentPane->GetCurView();
  const QModelIndex ind = _fileSysModel->index(itemPath);
  if (!ind.isValid()) {
    LOG_D("target lost, skip focus new one");
    return false;
  }
  view->clearSelection();
  view->setCurrentIndex(ind);
  return true;
}

bool FileXplorerEvent::on_revealInExplorer() const {
  // hasSelection: reveal with selection
  // noSelection: folder -> open, file -> open its dir
  auto* view = _contentPane->GetCurView();
  if (!view->selectionModel()->hasSelection()) {
    QString absPth = _contentPane->getRootPath();
    return FileTool::OpenLocalFileUsingDesktopService(absPth);
  } else {
    const QModelIndex curIndex{view->selectionModel()->currentIndex()};
    QString absPth = _contentPane->getFileFullPathAtIndex(curIndex);
    return FileTool::RevealInSystemExplorer(absPth);
  }
}

bool FileXplorerEvent::on_OpenInTerminal() const {
  auto vt = _contentPane->GetVt();
  if (!ViewTypeTool::IsOpenInTerminalAvail(vt)) {
    LOG_WARN_NP("[Skip] Open In Terminal", _contentPane->GetCurViewName());
    return false;
  }
  const QString path = _contentPane->getRootPath();
  const QFileInfo fi{path};
  if (!fi.exists()) {
    LOG_D("path[%s] not exist", qPrintable(path));
    return false;
  }
#ifdef _WIN32
  LOG_W("WINDOWS not support now");
  return false;
#else
  const QString pth = QDir::toNativeSeparators(path);
  QProcess process;
  QStringList args;
  process.setProgram("gnome-terminal");
  args << QString("--working-directory=%1").arg(pth);
  process.setArguments(args);
  return process.startDetached(); // Start the process in detached mode instead of start
#endif
}

bool FileXplorerEvent::on_forceRefreshFileSystemModel() {
  const auto vt = _contentPane->GetVt();
  if (!ViewTypeTool::isFSView(vt)) {
    return true;
  }
  const QString currentPath = _contentPane->getRootPath();
  _fileSysModel->setRootPath("");
  _fileSysModel->setRootPath(currentPath);
  return true;
}

bool FileXplorerEvent::on_compress() {
  auto vt = _contentPane->GetVt();
  if (!ViewTypeTool::IsDecompressHereAvail(vt)) {
    LOG_INFO_P("[Skip] Compress", "viewName:%s", _contentPane->GetCurViewName());
    return false;
  }
  const QString workPath{_contentPane->getRootPath()};
  if (PathTool::isLinuxRootOrWinEmpty(workPath)) {
    LOG_WARN_P("[Skip] Invalid workPath", "workPath:%s", qPrintable(workPath));
    return false;
  }
  const QStringList& fileNames = _contentPane->getFileNamesRelativeToRootPath();
  if (fileNames.isEmpty()) {
    LOG_INFO_NP("[Skip] Compress", "nothing selected");
    return false;
  }
  const QString archiveFileName{PathTool::GetBaseName(workPath) + ".qz"};
  const QString archiveAbsFilePath{PathTool::Path2Join(workPath, archiveFileName)};
  ArchiveFilesWriter af;
  bool comRet = af.CompressNow(workPath, fileNames, archiveAbsFilePath, false);
  LOG_OE_P(comRet, "Compressed result", "%d items into %s", fileNames.size(), qPrintable(archiveAbsFilePath));
  return comRet;
}

bool FileXplorerEvent::on_deCompress() {
  auto vt = _contentPane->GetVt();
  if (!ViewTypeTool::IsDecompressHereAvail(vt)) {
    LOG_INFO_P("[Skip] Decompress", "viewName:%s", _contentPane->GetCurViewName());
    return false;
  }
  const QString workPath{_contentPane->getRootPath()};
  if (PathTool::isLinuxRootOrWinEmpty(workPath)) {
    LOG_WARN_P("[Skip] Invalid workPath", "workPath:%s", qPrintable(workPath));
    return false;
  }

  const QStringList& filesPath = _contentPane->getFileFullPaths();
  if (filesPath.isEmpty()) {
    LOG_INFO_P("Skip Decompress", "Nothing selected");
    return true;
  }
  for (const QString& filePath : filesPath) {
    ArchiveFilesReader af;
    bool bReadResult = af.ReadAchiveFile(filePath);
    if (!bReadResult) {
      LOG_ERR_NP("Cannot read this qz file", qPrintable(filePath));
      return false;
    }
    const QString& decompressedTo = QFileInfo(filePath).absolutePath();
    bool decompressedResult = af.DecompressToPath(decompressedTo);
    if (!decompressedResult) {
      LOG_ERR_P("Cannot decompress this qz file[%s] to path[%s]", qPrintable(filePath), qPrintable(decompressedTo));
      return false;
    }
  }
  LOG_OK_P("Decompress ok", "%d file(s) under %s", filesPath.size(), qPrintable(workPath));
  return true;
}

bool FileXplorerEvent::on_compressImgsByGroup() {
  if (!_contentPane->IsCurFSView()) {
    LOG_INFO_P("[Skip] Compress images", "viewName:%s", _contentPane->GetCurViewName());
    return false;
  }
  const QString pth{_contentPane->getRootPath()};
  ArchiveImagesRecusive air{true};
  int compressFolderCnt = air.CompressImgRecur(pth);
  LOG_INFO_P("[Ok] Compress images", "count: %d", compressFolderCnt);
  return true;
}

bool FileXplorerEvent::on_archivePreview(bool bChecked) {
  if (!bChecked) {
    return true;
  }
  auto vt = _contentPane->GetVt();
  if (!ViewTypeTool::IsDecompressHereAvail(vt)) {
    return false;
  }
  const QString filePath = _contentPane->getCurFileFullPath();
  if (filePath.isEmpty()) {
    LOG_INFO_NP("[Abort ArchivePreivew]", "nothing selected. empty path");
    return false;
  }
  bool previewRet = true;
  CHECK_NULLPTR_RETURN_FALSE(m_archivePreview);
  Archiver* pArchiverTemp = m_archivePreview->widget();
  previewRet = pArchiverTemp->operator()(filePath);
  return previewRet;
}

bool FileXplorerEvent::on_RedunImageFinder(bool bChecked) {
  if (!bChecked) {
    return true;
  }
  const QString pth = _contentPane->getRootPath();
  DuplicatesImagesFinder* pRedunImgTemp = m_redundantImageFinder->widget();
  if (pRedunImgTemp == nullptr) {
    return false;
  }
  bool finderRet = pRedunImgTemp->operator()(pth);
  return finderRet;
}

bool FileXplorerEvent::on_moveToTrashBin() {
  ViewTypeTool::ViewType vt = _contentPane->GetVt();
  if (!ViewTypeTool::IsRenameMoveRecycleAvail(vt)) {
    LOG_WARN_NP("[Abort] Current view not support MoveToTrashbin", _contentPane->GetCurViewName());
    return false;
  }
  const QString pth = _contentPane->getRootPath();
  if (PathTool::isLinuxRootOrWinEmpty(pth)) {
    LOG_WARN_NP("[Abort] Path not recyclable", pth);
    return false;
  }

  QString workpath;
  QStringList rel2names;
  QModelIndexList srcIndexes;
  std::tie(workpath, rel2names) = _contentPane->getRootPathAndRel2Name(srcIndexes);
  FileBatchOps::OpStatus recycleStatus = FileBatchOps::MoveToTrashSelected(workpath, rel2names);
  if (recycleStatus == FileBatchOps::OpStatus::ALL_SUCCEED) {
    switch (vt) {
      case ViewTypeTool::ViewType::SEARCH:
        _contentPane->m_searchSrcModel->RecycleSomething(srcIndexes);
        break;
      case ViewTypeTool::ViewType::SCENE:
        _contentPane->m_scenesModel->AfterJsonFilesNameRenamed(srcIndexes);
        break;
      case ViewTypeTool::ViewType::JSON:
        _contentPane->m_jsonModel->AfterJsonFilesNameRenamed(srcIndexes);
        break;
      default:
        break;
    }
  }
  return recycleStatus != FileBatchOps::OpStatus::PARTIAL_FAILED;
}

bool FileXplorerEvent::on_deletePermanently() {
  ViewTypeTool::ViewType vt = _contentPane->GetVt();
  if (!ViewTypeTool::IsRenameMoveRecycleAvail(vt)) {
    LOG_WARN_NP("[Abort] Current view not support DeletePermanently", _contentPane->GetCurViewName());
    return false;
  }
  const QString pth = _contentPane->getRootPath();
  if (PathTool::isLinuxRootOrWinEmpty(pth)) {
    LOG_WARN_NP("[Abort] Path not recyclable", pth);
    return false;
  }

  QString workpath;
  QStringList rel2names;
  QModelIndexList srcIndexes;
  std::tie(workpath, rel2names) = _contentPane->getRootPathAndRel2Name(srcIndexes);
  FileBatchOps::OpStatus recycleStatus = FileBatchOps::DeletePermanentlySelected(workpath, rel2names);
  if (recycleStatus == FileBatchOps::OpStatus::ALL_SUCCEED) {
    switch (vt) {
      case ViewTypeTool::ViewType::SEARCH:
        _contentPane->m_searchSrcModel->RecycleSomething(srcIndexes);
        break;
      case ViewTypeTool::ViewType::SCENE:
        _contentPane->m_scenesModel->AfterJsonFilesNameRenamed(srcIndexes);
        break;
      case ViewTypeTool::ViewType::JSON:
        _contentPane->m_jsonModel->AfterJsonFilesNameRenamed(srcIndexes);
        break;
      default:
        break;
    }
  }
  return recycleStatus != FileBatchOps::OpStatus::PARTIAL_FAILED;
}

void FileXplorerEvent::on_SelectAll() {
  auto* view = _contentPane->GetCurView();
  if (!view->hasFocus()) {
    return;
  }
  view->selectAll();
}

void FileXplorerEvent::on_SelectNone() {
  auto* view = _contentPane->GetCurView();
  if (!view->hasFocus()) {
    return;
  }
  view->clearSelection();
}

void FileXplorerEvent::on_SelectInvert() {
  QAbstractItemView* view = _contentPane->GetCurView();
  if (!view->hasFocus()) {
    return;
  }
  QModelIndex leftTop, rightBottom;
  std::tie(leftTop, rightBottom) = _contentPane->getTopLeftAndRightDownRectangleIndex();
  if (!leftTop.isValid() || !rightBottom.isValid()) {
    LOG_INFO_NP("[Skip] invert selection", "rectangle indexes invalid");
    return;
  }
  view->selectionModel()->select(QItemSelection{leftTop, rightBottom}, QItemSelectionModel::Toggle);
}

bool FileXplorerEvent::on_HarView() {
  if (!_contentPane->hasSelection()) {
    LOG_INFO_NP("Nothing selected", "return");
    return false;
  }
  const QString& fileAbsPath = _contentPane->getCurFileFullPath();
  if (!fileAbsPath.endsWith(".har", Qt::CaseInsensitive)) {
    LOG_INFO_NP("File extension is not .har", fileAbsPath);
    return false;
  }
  if (!QFile::exists(fileAbsPath)) {
    LOG_WARN_NP("Har file not exist", fileAbsPath);
    return false;
  }
  HarMgr* harMgr = new (std::nothrow) HarMgr;
  CHECK_NULLPTR_RETURN_FALSE(harMgr);
  harMgr->OpenHar(fileAbsPath);
  harMgr->show();
  return true;
}

int FileXplorerEvent::on_ShowDiskInfoTrendViewer() {
  const auto vt = _contentPane->GetVt();
  if (!ViewTypeTool::isFSView(vt)) {
    LOG_WARN_NP("[Abort] Current View type not support show DiskInfoTrendViewer", ViewTypeTool::c_str(vt));
    return -2;
  }
  const QString workPath = _fileSysModel->rootPath();
  if (PathTool::isPathAtShallowDepth(workPath)) {
    LOG_ERR_P("Update aborted",
              "Path [%s] is too close to root directory. "
              "System files may get read out at this level.",
              qPrintable(workPath));
    return -1;
  }
  const QString fileFullPath = SystemPath::SERIAL_NUMBER_TO_MOUNT_POINT_FOLDER_NAME_TABLE();
  DiskInfoTrendViewer dlg{QFileInfo{fileFullPath}.isFile() ? FileTool::StringTextReader(fileFullPath) : ""};
  dlg.ScanTxtUnderAFolder(workPath);
  return dlg.exec();
}

bool FileXplorerEvent::on_PlayVideo() const {
  auto vt = _contentPane->GetVt();
  if (!ViewTypeTool::IsOpenVideosAvail(vt)) {
    LOG_INFO_NP("[Abort] Current view not support Play Video", ViewTypeTool::c_str(vt));
    return false;
  }
  // if select an item, path selected path
  QString playPath = _contentPane->getCurFileFullPath();
  if (playPath.isEmpty() && ViewTypeTool::isFSView(vt)) {
    // if select nothing and file-system model, play current path
    playPath = _fileSysModel->rootPath();
  }
  if (PathTool::isRootOrEmpty(playPath)) {
    LOG_INFO_P("[Abort] Play", "playPath[%s]", qPrintable(playPath));
    return true;
  }
  if (!on_ShiftEnterPlayVideo(playPath)) {
    LOG_INFO_NP("[Failed] Play", playPath);
    return false;
  }
  LOG_OK_NP("Playing...", playPath);
  _logger->onMsgChanged(QString{"Playing... %1"}.arg(playPath), STATUS_ALERT_LEVEL::NORMAL);
  return true;
}

extern template struct RowHeightRegistry<CustomTableView>;
extern template struct RowHeightRegistry<CustomTreeView>;
void FileXplorerEvent::on_RowHeightChanged() {
  int beforeRowHeight = getConfig(MemoryKey::ROW_HEIGHT).toInt();
  QString msg{QString{"will be used in tableview/treeview.\nIt is recommend that %1"}.arg(MemoryKey::ROW_HEIGHT.v.data.i)};
  bool bOk{false};
  int newRowHeight = QInputDialog::getInt(nullptr, "Row height setting", msg, beforeRowHeight, 0, 9999, 1, &bOk);
  if (!bOk) {
    LOG_INFO_NP("[Cancel]", "User cancelled rowHeight setting");
    return;
  }
  if (newRowHeight == beforeRowHeight) {
    LOG_INFO_P("[Skip]", "rowHeight setting unchaned remains[%d]", beforeRowHeight);
    return;
  }
  LOG_OK_P("Row height changed", "value[%d]", newRowHeight);
  setConfig(MemoryKey::ROW_HEIGHT, newRowHeight);
  RowHeightRegistry<CustomTableView>::updateRegisteredWidgetsForAdjust(newRowHeight);
  RowHeightRegistry<CustomTreeView>::updateRegisteredWidgetsForAdjust(newRowHeight);
}

bool FileXplorerEvent::on_Merge(const bool isReverse) {
  if (!_contentPane->IsCurFSView()) {
    return false;
  }
  if (PathTool::isLinuxRootOrWinEmpty(_fileSysModel->rootPath())) {
    return false;
  }

  static const auto  GetMergeFromToPath = [](const QFileSystemModel* fsm, QModelIndex ind1, QModelIndex ind2, bool isReverse) -> std::pair<QString, QString> {
    QString fromPath{fsm->filePath(ind1)};
    QString toPath{fsm->filePath(ind2)};
    const bool shouldSwap = (ind1.row() < ind2.row()) ? isReverse : !isReverse;
    if (shouldSwap) {
      fromPath.swap(toPath);
    }
    return {fromPath, toPath};
  };

  const QAbstractItemView* view = _contentPane->GetCurView();
  const QModelIndexList& inds = view->selectionModel()->selectedRows();
  if (inds.size() != 2) {
    LOG_WARN_P("[Skip Merge] not 2 items", "selections count[%d] is not 2", inds.size());
    return false;
  }
  QString fromPath;
  QString toPath;
  std::tie(fromPath, toPath) = GetMergeFromToPath(_fileSysModel, inds.constFirst(), inds.constLast(), isReverse);
  if (!QFileInfo{fromPath}.isDir() || !QFileInfo{toPath}.isDir()) {
    LOG_WARN_P("[Skip Merge] not 2 folder", "%s\n%s", qPrintable(fromPath), qPrintable(toPath));
    return false;
  }
  using namespace ComplexOperation;
  ComplexMerge cm;
  BATCH_COMMAND_LIST_TYPE aBatch = cm.Merge(fromPath, toPath);
  if (!UndoRedo::GetInst().Do(aBatch)) {
    LOG_ERR_P("[Failed] Partial merge failed", "%s\n->\n%s", qPrintable(fromPath), qPrintable(toPath));
    return false;
  }
  LOG_OK_P("[Ok] All merged succeed", "%s\n->\n%s", qPrintable(fromPath), qPrintable(toPath));
  _logger->onMsgChanged(QString("Succeed merged folder into %1").arg(toPath), STATUS_ALERT_LEVEL::NORMAL);
  return true;
}

void FileXplorerEvent::on_TsFilesMerge() {
  auto vt = _contentPane->GetVt();
  if (!ViewTypeTool::isFSView(vt)) {
    LOG_WARN_NP("[Skip] Current view type not support ts merge", ViewTypeTool::c_str(vt));
    return;
  }
  if (!_contentPane->hasSelection()) {
    LOG_INFO_P("[Skip] User select nothing", "return");
    return;
  }
  const QStringList& tsNames = _contentPane->getFileNamesRelativeToRootPath();
  if (tsNames.size() < 2) {
    LOG_INFO_P("[Skip] User select too less file", "%d file", tsNames.size());
    return;
  }
  const QString& currentPath = _contentPane->getRootPath();
  bool mergeResult{false};
  QString largeTsAbsFilePath;
  std::tie(mergeResult, largeTsAbsFilePath) = TSFilesMerger::mergeTsFiles(currentPath, tsNames);
  if (!mergeResult) {
    LOG_ERR_P("[Failed] Merge ts file failed", "User selected %d file(s)", mergeResult);
    return;
  }
  LOG_OK_P("[Ok] Merge ts file succeed", "%d file(s) to\n%s", mergeResult, qPrintable(largeTsAbsFilePath));
  _logger->onMsgChanged(QString("Succeed merged ts file(s) into %1").arg(largeTsAbsFilePath), STATUS_ALERT_LEVEL::NORMAL);
}

bool FileXplorerEvent::on_Copy() {
  using namespace MimeDataHelper;
  MimeDataMember mimeDataRet = _contentPane->getFileFullPathsAndUrls();
  const auto vt = _contentPane->GetVt();
  if (ViewTypeTool::isFSView(vt)) {
    FillCutCopySomething<FileSystemModel>(*_contentPane->m_fsModel, mimeDataRet.srcIndexes, Qt::CopyAction);
  } else if (vt == ViewTypeTool::ViewType::SEARCH) {
    FillCutCopySomething<AdvanceSearchModel>(*_contentPane->m_searchSrcModel, mimeDataRet.srcIndexes, Qt::CopyAction);
  }

  const int pathCnt = WriteIntoSystemClipboard(mimeDataRet, Qt::CopyAction);
  _logger->onMsgChanged(QString("%1 path(s) been copied").arg(pathCnt), (pathCnt >= 0 ? STATUS_ALERT_LEVEL::NORMAL : STATUS_ALERT_LEVEL::ABNORMAL));
  return pathCnt >= 0;
}

bool FileXplorerEvent::on_Cut() {
  using namespace MimeDataHelper;
  MimeDataMember mimeDataRet = _contentPane->getFileFullPathsAndUrls();
  const auto vt = _contentPane->GetVt();
  if (ViewTypeTool::isFSView(vt)) {
    FillCutCopySomething<FileSystemModel>(*_contentPane->m_fsModel, mimeDataRet.srcIndexes, Qt::MoveAction);
  } else if (vt == ViewTypeTool::ViewType::SEARCH) {
    FillCutCopySomething<AdvanceSearchModel>(*_contentPane->m_searchSrcModel, mimeDataRet.srcIndexes, Qt::MoveAction);
  }
  const int pathCnt = WriteIntoSystemClipboard(mimeDataRet, Qt::MoveAction);
  _logger->onMsgChanged(QString("%1 path(s) been cut").arg(pathCnt), (pathCnt >= 0 ? STATUS_ALERT_LEVEL::NORMAL : STATUS_ALERT_LEVEL::ABNORMAL));
  return pathCnt >= 0;
}

bool FileXplorerEvent::on_Paste() {
  if (!_contentPane->IsCurFSView()) {
    LOG_WARN_NP("[Skip] Current view not support paste", _contentPane->GetCurViewName());
    return false;
  }
  const QString& rTo = _fileSysModel->rootPath();
  if (rTo == "C:/") {
    LOG_WARN_NP("Paste destination cannot be C:/", "Do this operation on system explorer.");
    return false;
  }
  if (PathTool::isLinuxRootOrWinEmpty(rTo)) {
    LOG_WARN_NP("[Paste Skip] Paste destination cannot be empty", rTo);
    return false;
  }
  auto* pMimeData = m_clipboard->mimeData();
  if (pMimeData == nullptr) {
    LOG_CRIT_NP("[Paste Skip] pMimeData is nullptr", "Cannot paste here");
    return false;
  }
  if (!pMimeData->hasUrls()) {
    LOG_CRIT_NP("[Paste Skip] no urls in Clipboard", "Cannot paste here");
    return false;
  }

  using namespace ComplexOperation;
  using namespace FileStructurePolicy;
  FileStuctureModeE fileStructMode{FileOpActs::GetInst().GetCurFileStructurePolicy()};
  if (fileStructMode == FileStuctureModeE::QUERY) {
    if (!QueryKeepStructureOrFlatten(fileStructMode)) {
      LOG_OK_NP("User cancel paste", "neither flatten or keep");
      return true;
    }
  }
  const Qt::DropAction dropAction = GetCutCopyModeFromNativeMimeData(*pMimeData);
  const bool dropRet = ViewHelper::onDropMimeData(pMimeData, dropAction, rTo, fileStructMode);
  _fileSysModel->ClearCopyAndCutDict();
  if (_contentPane->m_searchSrcModel != nullptr) {
    _contentPane->m_searchSrcModel->ClearCopyAndCutDict();
  }
  return dropRet;
}

bool FileXplorerEvent::on_NameStandardize() {
  if (!_contentPane->IsCurFSView()) {
    LOG_INFO_NP("[Skip] Current view not support NameStandardize", _contentPane->GetCurViewName());
    return false;
  }
  const QString currentPath{_fileSysModel->rootPath()};
  if (PathTool::isRootOrEmpty(currentPath)) {
    LOG_ERR_NP("currentPath is root or empty", currentPath);
    return false;
  }

  if (!InputDialogHelper::YesOrCancelBox(QMessageBox::Icon::Warning,
                                         QIcon{":img/NAME_RULER"},
                                         "Confirm Name Standardlizer?",
                                         QString{"All item(s) under [%1] will be <b>RENAMED RECURSIVELY</b>!"}.arg(currentPath),
                                         "", "")) {
    LOG_INFO_NP("[Skip] User cancel", "will not rename at all");
    return true;
  }
  auto* p = Notificator::progress(LOG_LVL_E::I, "Name standardlize", QString{"Start in path[%1]"}.arg(currentPath));
  CHECK_NULLPTR_RETURN_FALSE(p);

  FilesNameBatchStandardizer fnbs;
  if (!fnbs(currentPath)) {
    p->setProgressFailed();
    return false;
  }
  p->setProgressValue(100);
  return true;
}

bool FileXplorerEvent::on_FileClassify() {
  if (!_contentPane->IsCurFSView()) {
    LOG_INFO_NP("[Skip] Current view not support FileClassify", _contentPane->GetCurViewName());
    return false;
  }
  const QString currentPath{_fileSysModel->rootPath()};
  if (PathTool::isRootOrEmpty(currentPath)) {
    LOG_ERR_NP("currentPath is root or empty", currentPath);
    return false;
  }

  if (!InputDialogHelper::YesOrCancelBox(QMessageBox::Icon::Warning,                                            //
                                         QIcon{":img/PACK_FOLDERS"},                                            //
                                         "Confirm File Classify?",                                              //
                                         QString{"All item(s) under [%1] will be classfied!"}.arg(currentPath), //
                                         "", "")) {
    LOG_INFO_NP("[Skip] User cancel", "will not classfy files");
    return true;
  }

  ItemsPacker classfier;
  classfier(currentPath);

  auto* p = Notificator::progress(LOG_LVL_E::I, "File Classify", QString{"Start in path[%1] command(s) count[%2]"}.arg(currentPath).arg(classfier.CommandsCnt()));
  CHECK_NULLPTR_RETURN_FALSE(p);

  _fileSysModel->setRootPath(""); // switch to another path
  bool classifyResult = classfier.StartToRearrange();
  if (!classifyResult) {
    p->setProgressFailed();
  } else {
    p->setProgressValue(100);
  }

  auto* view = _contentPane->GetCurView();
  view->setRootIndex(_fileSysModel->setRootPath(currentPath));
  return classifyResult;
}

bool FileXplorerEvent::on_FileUnclassify() {
  if (!_contentPane->IsCurFSView()) {
    LOG_INFO_NP("[Skip] Current view not support FileUnclassify", _contentPane->GetCurViewName());
    return false;
  }
  const QString currentPath{_fileSysModel->rootPath()};
  if (PathTool::isRootOrEmpty(currentPath)) {
    LOG_ERR_NP("currentPath is root or empty", currentPath);
    return false;
  }

  if (!InputDialogHelper::YesOrCancelBox(QMessageBox::Icon::Warning,
                                         QIcon{":img/UNPACK_FOLDERS"},
                                         "Unpile Confirm (lag may cause)?",
                                         QString("All item(s) under [%1] will be unpile out!").arg(currentPath),
                                         "", "")) {
    LOG_INFO_NP("[Skip] User cancel", "will not unpile");
    return true;
  }

  _fileSysModel->setRootPath("");

  ItemsUnpacker unclassfier;
  unclassfier(currentPath);

  auto* p = Notificator::progress(LOG_LVL_E::I, "File Unclassify", QString{"Start in path[%1] command(s) count[%2]"}.arg(currentPath).arg(unclassfier.CommandsCnt()));
  CHECK_NULLPTR_RETURN_FALSE(p);

  bool unclassifyResult = unclassfier.StartToRearrange();
  if (!unclassifyResult) {
    p->setProgressFailed();
  } else {
    p->setProgressValue(100);
  }

  auto* view = _contentPane->GetCurView();
  view->setRootIndex(_fileSysModel->setRootPath(currentPath));
  return unclassifyResult;
}

bool FileXplorerEvent::on_RemoveDuplicateImages() {
  const auto vt = _contentPane->GetVt();
  if (!ViewTypeTool::isFSView(vt)) {
    LOG_WARN_NP("[Abort] Current View type not support RemoveDuplicateImages", ViewTypeTool::c_str(vt));
    return false;
  }

  const QString& currentPath = _fileSysModel->rootPath();
  if (PathTool::isRootOrEmpty(currentPath)) {
    LOG_WARN_NP("[Abort] Path root or empty", currentPath);
    return false;
  }
  if (!InputDialogHelper::YesOrCancelBox(QMessageBox::Icon::Warning,
                                         QIcon{},
                                         "Delete lower-resolution images?",
                                         QString{"Lower-resolution duplicates will be deleted.\nFolder:\n%1"}.arg(currentPath),
                                         "", "")) {
    LOG_INFO_NP("[Skip] User cancelled", "lower-resolution images not removed");
    return true;
  }
  int removedCnt = LowResImgsRemover()(currentPath);
  LOG_OK_P("Remove duplicate image(s) Finished", "count: %d", removedCnt);
  return true;
}

bool FileXplorerEvent::on_RemoveRedundantItem(RedundantRmv& remover) {
  const auto vt = _contentPane->GetVt();
  if (!ViewTypeTool::isFSView(vt)) {
    LOG_WARN_NP("[Abort] Current View type not support RemoveRedundantItem", ViewTypeTool::c_str(vt));
    return false;
  }
  const QString& currentPath = _fileSysModel->rootPath();
  if (PathTool::isRootOrEmpty(currentPath)) {
    LOG_ERR_NP("Path is root or empty", currentPath);
    return false;
  }
  const int cmdCnt = remover.Find(currentPath);
  return remover.Exec();
}

bool FileXplorerEvent::on_MoveCopyEventSkeleton(const Qt::DropAction& dropAct, QString dest) {
  const auto vt = _contentPane->GetVt();
  if (!ViewTypeTool::isFSView(vt)) {
    LOG_WARN_NP("[Abort] Current View type not support Move/Copy to", ViewTypeTool::c_str(vt));
    return false;
  }
  static const QMap<Qt::DropAction, QString> DROP_ACTION_2_STR{{Qt::DropAction::CopyAction, "COPY"}, {Qt::DropAction::MoveAction, "MOVE"}, {Qt::DropAction::IgnoreAction, "IGNORE"}};
  const QString& pOperationNameStr = DROP_ACTION_2_STR.value(dropAct, "IGNORE");
  auto* view = _contentPane->GetCurView();
  if (!view->selectionModel()->hasSelection()) {
    LOG_INFO_NP("Select Some File/Folder First", pOperationNameStr);
    return true;
  }
  const QString& l = _fileSysModel->rootPath();
  if (dest.isEmpty()) {
    dest = ChooseCopyDestination(l, view);
  }
  if (dest.isEmpty() || !QFileInfo{dest}.isDir()) {
    LOG_WARN_NP("Destination path invalid", dest);
    return true;
  }

  Qt::DropAction dropAction{Qt::DropAction::IgnoreAction};
  if (dropAct == Qt::DropAction::MoveAction) {
    setConfig(BehaviorKey::MOVE_TO_HISTORY, MoveToNewPathAutoUpdateActionText(dest, FileOpActs::GetInst().MOVE_TO_PATH_HISTORY));
  } else if (dropAct == Qt::DropAction::CopyAction) {
    setConfig(BehaviorKey::COPY_TO_HISTORY, MoveToNewPathAutoUpdateActionText(dest, FileOpActs::GetInst().COPY_TO_PATH_HISTORY));
  } else {
    LOG_D("DropAction[%d] is invalid", static_cast<int>(dropAct));
    return false;
  }

  QStringList lRels;
  for (const QModelIndex& ind : view->selectionModel()->selectedRows()) {
    lRels.append(_fileSysModel->filePath(ind));
  }
  using namespace ComplexOperation;
  int ret = DoDropAction(dropAction, lRels, dest, FileStuctureModeE::PRESERVE);
  if (ret < 0) {
    LOG_ERR_P(pOperationNameStr, "Failed. errorCode:%d", ret);
    return false;
  }
  LOG_OK_NP(pOperationNameStr, "All succeed");
  return true;
}

void FileXplorerEvent::on_RMV_FOLDER_BY_KEYWORD() {
  const QString& keyword = QInputDialog::getItem(_contentPane, "Input keyword here", "filter", {"Marvil Films", "Fox"});
  if (keyword.size() < 3) {
    QMessageBox::warning(_contentPane, "Ignore", "keyword too short:" + keyword);
    return;
  }
  FolderNameContainKeyRmv rirbk{keyword};
  FileXplorerEvent::on_RemoveRedundantItem(rirbk);
}

bool FileXplorerEvent::on_shadowRenamerActionsCreate() {
  const auto vt = _contentPane->GetVt();
  if (!ViewTypeTool::isFSView(vt)) {
    LOG_WARN_NP("[Abort] Current View type not support Create Shadow for Videos", ViewTypeTool::c_str(vt));
    return false;
  }
  const QString sourcePath = _fileSysModel->rootPath();
  QString title{"Create Shadow Path"};
  QString msg{"Source: " + sourcePath};
  if (!InputDialogHelper::YesOrCancelBox(QMessageBox::Icon::Question, QIcon{""}, title, msg, "", "")) {
    LOG_INFO_P("Skip Create Shadow", "User canceled[%s] under[%s]", qPrintable(title), qPrintable(sourcePath));
    return true;
  }
  using namespace ShadowRenamer;
  const int shadowFileCnt = onCreateStagingFile(sourcePath);
  LOG_OE_P(shadowFileCnt > 0, "Create Staging Files", "Cnt: %d", shadowFileCnt);
  return shadowFileCnt > 0;
}

bool FileXplorerEvent::on_shadowRenamerActionsSyncBack() {
  const auto vt = _contentPane->GetVt();
  if (!ViewTypeTool::isFSView(vt)) {
    LOG_WARN_NP("[Abort] Current View type not support Shadow Name Sync Back to Videos", ViewTypeTool::c_str(vt));
    return false;
  }
  const QString shadowFolder = _fileSysModel->rootPath();
  using namespace ShadowRenamer;
  bool bIsShadowFolder{false};
  QString sourcePath;
  std::tie(bIsShadowFolder, sourcePath) = ChopShadowPostFix(shadowFolder);
  if (!bIsShadowFolder) {
    LOG_WARN_NP("Not a shadow folder", shadowFolder);
    return false;
  }
  if (!QFile::exists(sourcePath)) {
    LOG_WARN_P("No need sync", "Source folder[%s] inexist", qPrintable(sourcePath));
    return false;
  }
  QString title{"Sync shadow files to videos"};
  QString msg {shadowFolder + "\n->\n" + sourcePath};
  if (!InputDialogHelper::YesOrCancelBox(QMessageBox::Icon::Question, QIcon{""}, title, msg, "", "")) {
    LOG_INFO_P("Skip Sync Back", "User canceled[%s] under[%s]", qPrintable(title), qPrintable(sourcePath));
    return true;
  }

  const std::pair<bool, SyncDetails> syncBackResult = SyncSourceFileByShadowFile(shadowFolder, sourcePath);
  const bool bProcedureOk = syncBackResult.first;
  LOG_OE_NP(bProcedureOk, "Sync Back", syncBackResult.second.logStr());
  return bProcedureOk;
}

bool FileXplorerEvent::on_shadowRenamerActionsShadowPath() {
  QAction* action = qobject_cast<QAction*>(sender());
  if (action == nullptr) {
    return false;
  }
  const auto vt = _contentPane->GetVt();
  if (!ViewTypeTool::isFSView(vt)) {
    LOG_WARN_NP("[Abort] Current View type not support Shadow Rename Operations", ViewTypeTool::c_str(vt));
    return false;
  }
  const QString shadowPath = _fileSysModel->rootPath();
  using namespace ShadowRenamer;
  if (!isStagingFileFolder(shadowPath)) {
    LOG_WARN_NP("Not a shadow folder", shadowPath);
    return false;
  }
  const auto& inst = ShadowRenamerActions::GetInst();
  if (action == inst.SHOW_STAGING_STATISTICS) {
    QMap<QString, QStringList> title2Items;
    const SyncDetails showStatistics = onShowStagingStatistics(shadowPath, &title2Items);
    LOG_OK_NP("See Statistics in log", showStatistics.logStr());
    StagingStatisticsDialog dlg{std::move(title2Items), nullptr};
    dlg.setModal(true);
    dlg.exec();
    return true;
  }

  const QString title{action->text()};
  const QString msg{"Under: " + shadowPath};
  if (!InputDialogHelper::YesOrCancelBox(QMessageBox::Icon::Question, QIcon{""}, title, msg, "", "")) {
    LOG_INFO_P("Skip", "User canceled[%s] under[%s]", qPrintable(title), qPrintable(shadowPath));
    return true;
  }
  if (action == inst.RECYCLE_SYNCED_STAGING_FILE) {
    std::pair<bool, int> recycleRet = onRecycleAlreadySyncedStagingFile(shadowPath);
    LOG_OE_P(recycleRet.first, "Recycle Already Synced Staging File", "Cnt: %d", recycleRet.second);
    return true;
  } else if (action == inst.RECYCLE_NO_NEED_SYNC_FILE) {
    std::pair<bool, int> recycleRet = onRecycleNoNeedSyncStagingFile(shadowPath);
    LOG_OE_P(recycleRet.first, "Recycle No Need Sync Staging File", "Cnt: %d", recycleRet.second);
    return true;
  }
  return false;
}

bool FileXplorerEvent::QueryKeepStructureOrFlatten(ComplexOperation::FileStuctureModeE& mode) {
  auto* msgBox = new (std::nothrow) QMessageBox(QMessageBox::Icon::Information, QString("Keep or Flatten System Structure?"), "Keep file system structure or flatten");
  msgBox->setWindowIcon(QIcon(":img/PASTE_ITEM"));
  msgBox->setStandardButtons(QMessageBox::StandardButton::Yes | QMessageBox::StandardButton::Cancel | QMessageBox::StandardButton::Apply);

  msgBox->button(QMessageBox::StandardButton::Apply)->setText("Keep");
  msgBox->button(QMessageBox::StandardButton::Apply)->setIcon(QIcon(":img/FILE_STRUCTURE_PRESERVE"));

  msgBox->button(QMessageBox::StandardButton::Yes)->setText("Flatten");
  msgBox->button(QMessageBox::StandardButton::Yes)->setIcon(QIcon(":img/FILE_STRUCTURE_FLATTEN"));

  msgBox->setDefaultButton(QMessageBox::StandardButton::Apply);

  const auto ret = msgBox->exec();
  switch (ret) {
    case QMessageBox::StandardButton::Apply: {
      mode = ComplexOperation::FileStuctureModeE::PRESERVE;
      break;
    }
    case QMessageBox::StandardButton::Yes: {
      mode = ComplexOperation::FileStuctureModeE::FLATTEN;
      break;
    }
    default:
      return false;
  }
  return true;
}
