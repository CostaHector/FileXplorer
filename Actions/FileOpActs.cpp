#include "FileOpActs.h"
#include "GlobalSwitches.h"
#include "StyleSheet.h"
#include "ImageTool.h"
#include "BehaviorKey.h"
#include "Configuration.h"
#include "MenuToolButton.h"
#include <QToolBar>

FileOpActs& FileOpActs::GetInst() {
  static FileOpActs fileOpIns;
  return fileOpIns;
}

FileOpActs::FileOpActs(QObject* parent)
  : QObject(parent)  //
{
  _REVEAL_IN_EXPLORER = new (std::nothrow) QAction(QIcon(":img/REVEAL_IN_EXPLORER"), tr("Reveal in Explorer"), this);
  _OPEN_IN_TERMINAL = new (std::nothrow) QAction(QIcon(":/TopSideToolBar/OPEN_IN_TERMINAL"), tr("Open in Terminal"), this);
  OPEN_AG = GetOPENActions();

  COPY_FULL_PATH = new (std::nothrow) QAction(QIcon(":img/COPY_FULL_PATH"), tr("Copy Fullpath"), this);
  COPY_PATH = new (std::nothrow) QAction(QIcon(":img/COPY_PATH"), tr("Copy Path"), this);
  COPY_NAME = new (std::nothrow) QAction(QIcon(":img/COPY_NAME"), tr("Copy Name"), this);

  COPY_RECORDS = new (std::nothrow) QAction(QIcon(":img/COPY_RECORD"), tr("Copy Records"), this);
  COPY_PATH_AG = GetCOPY_PATHActions();

  {
    NEW_FOLDER = new (std::nothrow) QAction(QIcon(":img/NEW_FOLDER"), tr("New Folder"), this);
    NEW_FOLDER->setShortcut(QKeySequence(Qt::ControlModifier | Qt::ShiftModifier | Qt::Key_N));
    NEW_FOLDER->setShortcutVisibleInContextMenu(true);
    NEW_FOLDER->setToolTip(QString("<b>%1 (%2)</b><br/> Create a new folder in current view.").arg(NEW_FOLDER->text(), NEW_FOLDER->shortcut().toString()));
    m_newFileActs.push_back(NEW_FOLDER);

    NEW_TEXT_FILE = new (std::nothrow) QAction(QIcon(":img/NEW_TEXT_DOCUMENT"), tr("New Text"), this);
    NEW_TEXT_FILE->setShortcut(QKeySequence(Qt::ControlModifier | Qt::ShiftModifier | Qt::Key_T));
    NEW_TEXT_FILE->setShortcutVisibleInContextMenu(true);
    NEW_TEXT_FILE->setToolTip(QString("<b>%1 (%2)</b><br/> Create a new text document in current view.").arg(NEW_TEXT_FILE->text(), NEW_TEXT_FILE->shortcut().toString()));
    m_newFileActs.push_back(NEW_TEXT_FILE);

    NEW_JSON_FILE = new (std::nothrow) QAction(QIcon(":img/NEW_JSON_FILE"), tr("New Json"), this);
    NEW_JSON_FILE->setShortcut(QKeySequence(Qt::ControlModifier | Qt::ShiftModifier | Qt::Key_J));
    NEW_JSON_FILE->setShortcutVisibleInContextMenu(true);
    NEW_JSON_FILE->setToolTip(QString("<b>%1 (%2)</b><br/> Create a new json file in current view.").arg(NEW_JSON_FILE->text(), NEW_JSON_FILE->shortcut().toString()));
    m_newFileActs.push_back(NEW_JSON_FILE);

    BATCH_NEW_FILES = new (std::nothrow) QAction(QIcon(":img/NEW_TEXT_DOCUMENTS"), tr("New Files"), this);
    BATCH_NEW_FILES->setToolTip(QString("<b>%1 (%2)</b><br/>").arg(BATCH_NEW_FILES->text(), BATCH_NEW_FILES->shortcut().toString()) +
                                "Create a batch of files with specified pattern given.<br/>"
                                "e.g. Given pattern:<br/>"
                                "\"Page %03d.txt$1$10\"<br/>"
                                "it will create ten text documents numbered by Page 001,002,...,009 respectively.");
    m_newFileActs.push_back(BATCH_NEW_FILES);

    BATCH_NEW_FOLDERS = new (std::nothrow) QAction(QIcon(":img/NEW_FOLDERS"), tr("New Folders"), this);
    BATCH_NEW_FOLDERS->setToolTip(QString("<b>%1 (%2)</b><br/>").arg(BATCH_NEW_FOLDERS->text(), BATCH_NEW_FOLDERS->shortcut().toString()) +
                                  "Create a batch of folders with specified pattern given.<br/>"
                                  "e.g. Given pattern:<br/>"
                                  "\"Page %03d$1$10\"<br/>"
                                  "it will create ten folders numbered by Page 001,002,...,009 respectively.");
    m_newFileActs.push_back(BATCH_NEW_FOLDERS);

    NEW_DVD_INFO = new (std::nothrow) QAction(QIcon(":img/NEW_DVD_INFO"), tr("New DVD Info"), this);
    NEW_DVD_INFO->setToolTip(QString("<b>%1 (%2)</b><br/>").arg(NEW_DVD_INFO->text(), NEW_DVD_INFO->shortcut().toString()) +
                             "Create a .dvd metadata file that stores total size, total duration, and an MD5 checksum, allowing rapid database rebuilds without rescanning the original DVD files.");
    m_newFileActs.push_back(NEW_DVD_INFO);
  }


  {
    // 根据NFO.xml文件, 生成对应的json文件
    m_createJsonFromNfoXmlAct = new (std::nothrow) QAction(QIcon{":/TopSideToolBar/NFO_XML_FILE"}, tr("Nfo Xml to Json"), this);
    m_createJsonFromNfoXmlAct->setToolTip("Generate a corresponding JSON file from an NFO XML file.");
    m_convertFileActs.push_back(m_createJsonFromNfoXmlAct);
    // 统一视频元信息记录行的格式为"全路径\t大小\t时长\t分组id"
    m_normalizeVideoMetaRecordFileAct = new (std::nothrow) QAction(QIcon{":/TopSideToolBar/META_INFO_RECORD_NORMALIZER"}, tr("Meta Records Normalizer"), this);
    m_normalizeVideoMetaRecordFileAct->setToolTip("Standardize video metadata records into the fixed format: full_path\\tsize\\tduration\\tgroup_id");
    m_convertFileActs.push_back(m_normalizeVideoMetaRecordFileAct);
    // 将txt文件中的内容插入到同Base名的Json的Detail字段值中, 成功时将删除该txt文件
    m_mergeTextFileContentIntoJsonDetailFieldAct = new (std::nothrow) QAction(QIcon{":/TopSideToolBar/MERGE_TEXT_FILE_INTO_JSON"}, tr("Merge Text into JSON Detail"), this);
    m_mergeTextFileContentIntoJsonDetailFieldAct->setToolTip("Insert text file content into the \"Detail\" field of the matching base-name JSON file.\n"
                                                             "The source text file will be deleted on success.");
    m_convertFileActs.push_back(m_mergeTextFileContentIntoJsonDetailFieldAct);
  }



  _MOVE_TO = new (std::nothrow) QAction(QIcon(":img/MV_TO_COMMAND_PATH"), tr("Move to"), this);
  _COPY_TO = new (std::nothrow) QAction(QIcon(":img/CP_TO_COMMAND_PATH"), tr("Copy to"), this);
  MOVE_COPY_TO = GetMOVE_COPY_TOActions();

  MOVE_TO_PATH_HISTORY = GetMOVE_COPY_TO_PATH_HistoryActions(BehaviorKey::MOVE_TO_HISTORY);
  COPY_TO_PATH_HISTORY = GetMOVE_COPY_TO_PATH_HistoryActions(BehaviorKey::COPY_TO_HISTORY);

  InitFileStructureActions();

  _RESTART_FILE_SYSTEM_WATCHER = new (std::nothrow) QAction{QIcon{":img/REFRESH_THIS_PATH"}, tr("Restart watcher"), this};
  _RESTART_FILE_SYSTEM_WATCHER->setShortcutVisibleInContextMenu(true);
  _RESTART_FILE_SYSTEM_WATCHER->setToolTip("Restart the internal file system watcher for the current root path."
                                           "This releases any file handles held by the watcher, "
                                           "which may unlock files that remain 'in use' after a failed rename or delete operation.");

  _UNLOCK_OCCUPIED_FILES = new (std::nothrow) QAction{QIcon{":img/_UNLOCK_OCCUPIED_FILES"}, tr("Unlock Occupied Files"), this};
  _UNLOCK_OCCUPIED_FILES->setShortcutVisibleInContextMenu(true);
  _UNLOCK_OCCUPIED_FILES->setToolTip("Release occupied files and folders to allow renaming, moving, recycling, or deleting them.");

  MOVE_TO_TRASHBIN = new (std::nothrow) QAction(QIcon(":img/MOVE_TO_TRASH_BIN"), tr("Recycle"), this);
  MOVE_TO_TRASHBIN->setShortcutVisibleInContextMenu(true);
  MOVE_TO_TRASHBIN->setToolTip(QString("<b>%1 (%2)</b><br/> Move the selected item(s) to the Recyle Bin.")
                                   .arg(MOVE_TO_TRASHBIN->text(), MOVE_TO_TRASHBIN->shortcut().toString()));
  DELETE_PERMANENTLY = new (std::nothrow) QAction(QIcon(":img/DELETE_ITEMS_PERMANENTLY"), tr("Delete Permanently"), this);
  DELETE_PERMANENTLY->setShortcutVisibleInContextMenu(true);
  DELETE_PERMANENTLY->setToolTip(QString("<b>%1 (%2)</b><br/> Delete the selected item(s) permanently")
                                     .arg(DELETE_PERMANENTLY->text(), DELETE_PERMANENTLY->shortcut().toString()));

  CONFIRM_BEFORE_MOVE_TO_TRASH = new (std::nothrow) QAction(tr("Show recycle confirmation"), this);
  CONFIRM_BEFORE_MOVE_TO_TRASH->setShortcutVisibleInContextMenu(true);
  CONFIRM_BEFORE_MOVE_TO_TRASH->setToolTip("Show a confirmation dialog when recycling more than one file. Enabled by default.");
  GlobalSwitches::InitConfirmBeforeMoveToTrashSw();
  const bool bShowConfirmDialogBeforeRecycleOr = GlobalSwitches::IsConfirmBeforeMoveToTrash();
  CONFIRM_BEFORE_MOVE_TO_TRASH->setCheckable(true);
  CONFIRM_BEFORE_MOVE_TO_TRASH->setChecked(bShowConfirmDialogBeforeRecycleOr);
  connect(CONFIRM_BEFORE_MOVE_TO_TRASH, &QAction::toggled, &GlobalSwitches::SetConfirmBeforeBeforeMoveToTrashSw);

  UNDO_OPERATION = new (std::nothrow) QAction(QIcon(":img/UNDO"), tr("Undo"), this);
  REDO_OPERATION = new (std::nothrow) QAction(QIcon(":img/REDO"), tr("Redo"), this);
  UNDO_REDO_RIBBONS = Get_UNDO_REDO_OPERATIONS_Actions();

  CUT = new (std::nothrow) QAction(QIcon(":img/CUT_ITEM"), tr("Cut"), this);
  COPY = new (std::nothrow) QAction(QIcon(":img/COPY_ITEM"), tr("Copy"), this);
  PASTE = new (std::nothrow) QAction(QIcon(":img/PASTE_ITEM"), tr("Paste"), this);
  CUT_COPY_PASTE = Get_CUT_COPY_PASTE_OPERATIONS_Actions();

  MERGE = new (std::nothrow) QAction(QIcon(":img/FOLDER_MERGE_TO_FIRST"), tr("Merged to Front"), this);
  MERGE_REVERSE = new (std::nothrow) QAction(QIcon(":img/FOLDER_MERGE_TO_LAST"), tr("Merge to Back"), this);
  FOLDER_MERGE = FolderMergeActions();

  _TS_FILES_MERGE = new (std::nothrow) QAction(QIcon(":img/TS_FILES_MERGE"), tr("Merged TS Files"), this);
  _TS_FILES_MERGE->setToolTip(
      "Merges selected TS files in your chosen order (minimum 2 files).<br/>"
      "<b>Warning: Output sequence in merged file matches your selection order.</b>");

  SELECT_ALL = new (std::nothrow) QAction(QIcon(":/TopSideToolBar/SELECT_ALL"), tr("Select All"), this);
  SELECT_NONE = new (std::nothrow) QAction(QIcon(":/TopSideToolBar/SELECT_NONE"), tr("Select None"), this);
  SELECT_INVERT = new (std::nothrow) QAction(QIcon(":/TopSideToolBar/SELECT_INVERT"), tr("Invert Selection"), this);
  SELECTION_RIBBONS = Get_SELECTION_RIBBON_Action();

  _PACK_FOLDERS = new (std::nothrow) QAction(QIcon(":img/PACK_FOLDERS"), tr("Packer"), this);
  _UNPACK_FOLDERS = new (std::nothrow) QAction(QIcon(":img/UNPACK_FOLDERS"), tr("Unpacker"), this);
  _RETURN_ERROR_CODE_UPON_ANY_FAILURE = new (std::nothrow) QAction(QIcon(":img/FAIL_FAST"), tr("Fail Fast"), this);
  _LONG_PATH_FINDER = new (std::nothrow) QAction(QIcon(":img/LONG_PATH_FINDER"), tr("Long Path Finder"), this);
  _RMV_EMPTY_FOLDER = new (std::nothrow) QAction(tr("Rmv empty folders"), this);
  _RMV_01_FILE_FOLDER = new (std::nothrow) QAction(tr("Rmv 0/1 file folders"), this);
  _RMV_FOLDER_BY_KEYWORD = new (std::nothrow) QAction(tr("Rmv folders by keyword"), this);
  _DUPLICATE_IMAGES_FINDER = new (std::nothrow) QAction(QIcon(":img/DUPLICATE_IMAGES_FINDER"), tr("Duplicate Images Finder"), this);
  _LOW_RESOLUTION_IMGS_RMV = new (std::nothrow) QAction(QIcon(":img/LOW_RESOLUTION_IMGS_RMV"), tr("Low Resolution Imgs Rmv"), this);
  _DUPLICATE_VIDEOS_FINDER = new (std::nothrow) QAction(QIcon(":img/DUPLICATE_VIDEOS_FINDER"), tr("Duplicate Videos Finder"), this);
  FolderFileCategoryProcess();

  _FORCE_RESEARCH = new (std::nothrow) QAction{QIcon{":img/FORCE_RESEARCH"}, tr("Force Research"), this};

  subscribe();
}

void FileOpActs::subscribe() {
  connect(_UNLOCK_OCCUPIED_FILES, &QAction::triggered, this, &FileOpActs::unlockOccupiedFiles);
}

QActionGroup* FileOpActs::GetMOVE_COPY_TOActions() {
  _MOVE_TO->setShortcutVisibleInContextMenu(true);
  _MOVE_TO->setToolTip(QString("<b>%1 (%2)</b><br/> Move the selected item(s) to the location one specified later")
                           .arg(_MOVE_TO->text(), _MOVE_TO->shortcut().toString()));
  _COPY_TO->setShortcutVisibleInContextMenu(true);
  _COPY_TO->setToolTip(QString("<b>%1 (%2)</b><br/> Copy the selected item(s) to the location one specified later")
                           .arg(_COPY_TO->text(), _COPY_TO->shortcut().toString()));

  QActionGroup* actionGroup = new (std::nothrow) QActionGroup(this);
  actionGroup->addAction(_MOVE_TO);
  actionGroup->addAction(_COPY_TO);
  return actionGroup;
}

QActionGroup* FileOpActs::GetMOVE_COPY_TO_PATH_HistoryActions(const KV& memoryKey) {
  QString historyStr = Configuration().value(memoryKey.name, memoryKey.toVariant()).toString();
  QStringList historyList = historyStr.split('\n');
  QActionGroup* actionGroup = new (std::nothrow) QActionGroup(this);
  for (const QString& path : historyList) {
    QAction* tempPath = new (std::nothrow) QAction(ImageTool::GetBuiltInIcon(QStyle::StandardPixmap::SP_DirIcon), path);
    tempPath->setCheckable(false);
    actionGroup->addAction(tempPath);
  }
  return actionGroup;
}

QActionGroup* FileOpActs::Get_CUT_COPY_PASTE_OPERATIONS_Actions() {
  CUT->setShortcut(QKeySequence(Qt::ControlModifier | Qt::Key_X));
  CUT->setShortcutVisibleInContextMenu(true);
  CUT->setToolTip(QString("<b>%1 (%2)</b><br/> Copy the selected item(s) to the clipboard.").arg(CUT->text(), CUT->shortcut().toString()));

  COPY->setShortcut(QKeySequence(Qt::ControlModifier | Qt::Key_C));
  COPY->setShortcutVisibleInContextMenu(true);
  COPY->setToolTip(QString("<b>%1 (%2)</b><br/> Move the selected item(s) to the clipboard.").arg(COPY->text(), COPY->shortcut().toString()));

  PASTE->setShortcut(QKeySequence(Qt::ControlModifier | Qt::Key_V));
  PASTE->setShortcutVisibleInContextMenu(true);
  PASTE->setToolTip(
      QString("<b>%1 (%2)</b><br/> Paste the contents of clipboard to the current location.").arg(PASTE->text(), PASTE->shortcut().toString()));

  QActionGroup* actionGroup = new (std::nothrow) QActionGroup(this);
  actionGroup->addAction(CUT);
  actionGroup->addAction(COPY);
  actionGroup->addAction(PASTE);
  return actionGroup;
}

QActionGroup* FileOpActs::Get_UNDO_REDO_OPERATIONS_Actions() {
  UNDO_OPERATION->setShortcut(QKeySequence(Qt::ControlModifier | Qt::Key_Z));
  UNDO_OPERATION->setShortcutVisibleInContextMenu(true);
  UNDO_OPERATION->setToolTip(QString("<b>%1 (%2)</b><br/>").arg(UNDO_OPERATION->text(), UNDO_OPERATION->shortcut().toString()));

  REDO_OPERATION->setShortcut(QKeySequence(Qt::ControlModifier | Qt::Key_Y));
  REDO_OPERATION->setShortcutVisibleInContextMenu(true);
  REDO_OPERATION->setToolTip(QString("<b>%1 (%2)</b><br/>").arg(REDO_OPERATION->text(), REDO_OPERATION->shortcut().toString()));

  QActionGroup* actionGroup = new (std::nothrow) QActionGroup(this);
  actionGroup->addAction(UNDO_OPERATION);
  actionGroup->addAction(REDO_OPERATION);
  actionGroup->setExclusionPolicy(QActionGroup::ExclusionPolicy::None);
  foreach (QAction* act, actionGroup->actions()) {
    act->setCheckable(false);
  }
  return actionGroup;
}

QActionGroup* FileOpActs::Get_SELECTION_RIBBON_Action() {
  //        SELECT_ALL->setShortcut(QKeySequence(Qt::ControlModifier | Qt::Key_A));
  SELECT_ALL->setShortcutVisibleInContextMenu(true);
  SELECT_ALL->setToolTip(QString("<b>%1 (%2)</b><br/> Select all item(s) in this view.").arg(SELECT_ALL->text(), SELECT_ALL->shortcut().toString()));

  SELECT_NONE->setShortcutVisibleInContextMenu(true);
  SELECT_NONE->setToolTip(QString("<b>%1 (%2)</b><br/> Clear all your selections.").arg(SELECT_NONE->text(), SELECT_NONE->shortcut().toString()));

  SELECT_INVERT->setShortcutVisibleInContextMenu(true);
  SELECT_INVERT->setToolTip(QString("<b>%1 </b><br/> Reverse the current selections.").arg(SELECT_INVERT->text()));

  QActionGroup* actionGroup = new (std::nothrow) QActionGroup(this);
  actionGroup->addAction(SELECT_ALL);
  actionGroup->addAction(SELECT_NONE);
  actionGroup->addAction(SELECT_INVERT);
  actionGroup->setExclusionPolicy(QActionGroup::ExclusionPolicy::None);
  foreach (QAction* act, actionGroup->actions()) {
    act->setCheckable(false);
  }
  return actionGroup;
}

auto FileOpActs::GetOPENActions() -> QActionGroup* {
  _REVEAL_IN_EXPLORER->setShortcut(QKeySequence(Qt::ControlModifier | Qt::Key_O));
  _REVEAL_IN_EXPLORER->setShortcutVisibleInContextMenu(true);
  _REVEAL_IN_EXPLORER->setToolTip(QString("<b>%1 (%2)</b><br/> Reveal items in system file explorer")
                                      .arg(_REVEAL_IN_EXPLORER->text(), _REVEAL_IN_EXPLORER->shortcut().toString()));

  _OPEN_IN_TERMINAL->setShortcut(QKeySequence(Qt::ControlModifier | Qt::AltModifier | Qt::Key_T));
  _OPEN_IN_TERMINAL->setShortcutVisibleInContextMenu(true);

  _OPEN_IN_TERMINAL->setToolTip(QString("<b>%1 (%2)</b><br/>"
                                        "Open current view path in terminal")
                                    .arg(_OPEN_IN_TERMINAL->text(), _OPEN_IN_TERMINAL->shortcut().toString()));

  QActionGroup* actionGroup = new (std::nothrow) QActionGroup(this);
  actionGroup->addAction(_REVEAL_IN_EXPLORER);
  actionGroup->addAction(_OPEN_IN_TERMINAL);
  actionGroup->setExclusionPolicy(QActionGroup::ExclusionPolicy::None);
  foreach (QAction* act, actionGroup->actions()) {
    act->setCheckable(false);
  }
  return actionGroup;
}

QActionGroup* FileOpActs::GetCOPY_PATHActions() {
  COPY_FULL_PATH->setShortcut(QKeySequence(Qt::Modifier::CTRL | Qt::Modifier::SHIFT | Qt::Key::Key_Insert));
  COPY_FULL_PATH->setToolTip(
      QString("<b>%1 (%2)</b><br/>. <b>path/name</b> <br/>Copy the absolute file name of the selected item(s) to the clipboard.")
          .arg(COPY_FULL_PATH->text(), COPY_FULL_PATH->shortcut().toString()));
  COPY_FULL_PATH->setShortcutVisibleInContextMenu(true);

  COPY_PATH->setToolTip(QString("<b>%1 (%2)</b><br/> <b>path</b>/name <br/>Copy the directory of the selected item(s) to the clipboard.")
                            .arg(COPY_PATH->text(), COPY_PATH->shortcut().toString()));
  COPY_PATH->setShortcutVisibleInContextMenu(true);

  COPY_NAME->setShortcut(QKeySequence(Qt::Modifier::CTRL | Qt::Key::Key_Insert));
  COPY_NAME->setToolTip(QString("<b>%1 (%2)</b><br/> path/<b>name</b> <br/>Copy the name of the selected item(s) to the clipboard.")
                            .arg(COPY_NAME->text(), COPY_NAME->shortcut().toString()));
  COPY_NAME->setShortcutVisibleInContextMenu(true);

  COPY_RECORDS->setShortcut(QKeySequence(Qt::Modifier::CTRL | Qt::Modifier::SHIFT | Qt::Key::Key_C));
  COPY_RECORDS->setToolTip(QString("<b>%1 (%2)</b><br/> Copy the selected records, especially name, size, and prepath")
                               .arg(COPY_RECORDS->text(), COPY_RECORDS->shortcut().toString()));
  COPY_RECORDS->setShortcutVisibleInContextMenu(true);

  QActionGroup* actionGroup = new (std::nothrow) QActionGroup(this);
  actionGroup->addAction(COPY_FULL_PATH);
  actionGroup->addAction(COPY_PATH);
  actionGroup->addAction(COPY_NAME);
  actionGroup->addAction(COPY_RECORDS);
  actionGroup->setExclusionPolicy(QActionGroup::ExclusionPolicy::None);

  foreach (QAction* act, actionGroup->actions()) {
    act->setCheckable(false);
  }
  return actionGroup;
}

QActionGroup* FileOpActs::FolderMergeActions() {
  MERGE->setShortcut(QKeySequence(Qt::AltModifier | Qt::Key_M));
  MERGE->setShortcutVisibleInContextMenu(true);
  MERGE->setToolTip(QString("<b>%1 (%2)</b><br/> Given folderA and folderB, B+=A").arg(MERGE->text(), MERGE->shortcut().toString()));

  MERGE_REVERSE->setShortcut(QKeySequence(Qt::AltModifier | Qt::ShiftModifier | Qt::Key_M));
  MERGE_REVERSE->setShortcutVisibleInContextMenu(true);
  MERGE_REVERSE->setToolTip(
      QString("<b>%1 (%2)</b><br/> Given folderA and folderB, B+=A").arg(MERGE_REVERSE->text(), MERGE_REVERSE->shortcut().toString()));

  QActionGroup* actionGroup = new (std::nothrow) QActionGroup(this);
  actionGroup->addAction(MERGE);
  actionGroup->addAction(MERGE_REVERSE);
  return actionGroup;
}

void FileOpActs::FolderFileCategoryProcess() {
  _PACK_FOLDERS->setToolTip(
      "<b>Category Files/Folders Name under current view path</b><br/>"
      "Move [A.mp4, A.jpg, A.json]<br/>"
      "To Folder A");
  _UNPACK_FOLDERS->setToolTip(
      "<b>Unpack items from folders to current view path</b><br/>"
      "Move 3 item(s) under path/{A.mp4, A.jpg, A.json}<br/>"
      "To path");
  _RETURN_ERROR_CODE_UPON_ANY_FAILURE->setCheckable(true);
  _RETURN_ERROR_CODE_UPON_ANY_FAILURE->setToolTip(
      "<b>Fail fast</b><br/>"
      "When enabled, <b>immediately return</b> error code if any command fails.<br/>"
      "Otherwise, <b>continue executing</b> remaining commands despite partial failures.");
  _LONG_PATH_FINDER->setToolTip(
      "<b>Long path finder</b><br/>"
      "find out all too long path(s), then chop one section from full path, say the second to last section");
  _LOW_RESOLUTION_IMGS_RMV->setToolTip(
      "<b>Remove Files/Folders whose names in specified pattern under current view path</b><br/>"
      "NAME - {$resolution}.FILETYPE<br/>"
      "It work for any file name meet following resolution pattern.<br/>"
      "Given: [A - 480p, A - 720p, A - 1080p, A - 2160p, A - 4K]<br/>"
      "Result: only A - 2160p will be kept, and others will moved to trashbin.");

  _RMV_01_FILE_FOLDER->setToolTip(
      "<b>Remove empty folders or 1 file folders under current view path</b><br/>"
      "1. Delete empty folders;<br/>"
      "2. If a folder contains only a SINGLE file and the difference between the file name length and the folder name length <= 5 characters.<br/>"
      "Move the file up one level (to the parent directory) and then delete the folder.");
  _RMV_EMPTY_FOLDER->setToolTip(
      "<b>Recursively remove empty folders under current view path</b><br/>"
      "Only folders that contain no files and whose subfolders are all empty will be removed.");
  _RMV_FOLDER_BY_KEYWORD->setToolTip(
      "<b>Remove folders whose name contain the specified keyword under current view path </b><br/>"
      "1. skip if folder contains sub directory;<br/>"
      "2. skip if folder items count > 10;<br/>"
      "3. skip if folder contains videos;");
  _DUPLICATE_VIDEOS_FINDER->setToolTip(
      "<b>Differ videos by duration or filesize</b><br/>"
      "Let it easy to find duplicate videos from videos size/duration/file name dimension.");
  _DUPLICATE_VIDEOS_FINDER->setCheckable(true);
  _DUPLICATE_IMAGES_FINDER->setToolTip(
      "<b>Find empty or duplicate images</b><br/>"
      "Let it easy to operate on empty or duplicate(already exist) images");
  _DUPLICATE_IMAGES_FINDER->setCheckable(true);

  GlobalSwitches::InitReturnErrorCodeUponAnyFailureSw();
  const bool bFastFail = GlobalSwitches::IsReturnErrorCodeUponAnyFailureSw();
  _RETURN_ERROR_CODE_UPON_ANY_FAILURE->setChecked(bFastFail);
  connect(_RETURN_ERROR_CODE_UPON_ANY_FAILURE, &QAction::toggled, &GlobalSwitches::SetReturnErrorCodeUponAnyFailureSw);
}

void FileOpActs::InitFileStructureActions() {
  using namespace FileStructurePolicy;
  FILE_STRUCTURE_QRY_BEFORE_PASTE = new (std::nothrow) QAction{QIcon(":img/FILE_STRUCTURE_QUERY"), tr("Query")};
  FILE_STRUCTURE_QRY_BEFORE_PASTE->setToolTip("Query file structure before procceed each paste operation.");
  FILE_STRUCTURE_QRY_BEFORE_PASTE->setCheckable(true);

  FILE_STRUCTURE_PRESERVE = new (std::nothrow) QAction{QIcon(":img/FILE_STRUCTURE_PRESERVE"), tr("Preserve")};
  FILE_STRUCTURE_PRESERVE->setToolTip("Set preserve file structure by default");
  FILE_STRUCTURE_PRESERVE->setCheckable(true);

  FILE_STRUCTURE_FLATTEN = new (std::nothrow) QAction{QIcon(":img/FILE_STRUCTURE_FLATTEN"), tr("Flatten")};
  FILE_STRUCTURE_FLATTEN->setToolTip("Set flatten file structure by default");
  FILE_STRUCTURE_FLATTEN->setCheckable(true);

  mFileStructureIntAction.init({{FILE_STRUCTURE_QRY_BEFORE_PASTE, FileStuctureModeE::QUERY},  //
                                {FILE_STRUCTURE_PRESERVE, FileStuctureModeE::PRESERVE},       //
                                {FILE_STRUCTURE_FLATTEN, FileStuctureModeE::FLATTEN}},
                               DEFAULT_FILE_STRUCTURE_MODE, QActionGroup::ExclusionPolicy::Exclusive);
  const int fileStructureModeInt = Configuration().value(BehaviorKey::FILESYSTEM_STRUCTURE.name, BehaviorKey::FILESYSTEM_STRUCTURE.toVariant()).toInt();
  FileStuctureModeE fileStructureMode = mFileStructureIntAction.intVal2Enum(fileStructureModeInt);
  mFileStructureIntAction.setCheckedIfActionExist(fileStructureMode);
}

QToolBar* FileOpActs::GetFolderOperationModeTb(QWidget* parent) {
  auto* folderOperationModeTB = new (std::nothrow) QToolBar{"File System Structure Mode", parent};
  CHECK_NULLPTR_RETURN_NULLPTR(folderOperationModeTB);
  folderOperationModeTB->setOrientation(Qt::Orientation::Vertical);
  folderOperationModeTB->addActions(CUT_COPY_PASTE->actions());
  folderOperationModeTB->setToolButtonStyle(Qt::ToolButtonStyle::ToolButtonTextBesideIcon);
  folderOperationModeTB->setIconSize(QSize(IMAGE_SIZE::TABS_ICON_IN_MENU_16, IMAGE_SIZE::TABS_ICON_IN_MENU_16));
  SetLayoutAlightment(folderOperationModeTB->layout(), Qt::AlignmentFlag::AlignLeft);
  return folderOperationModeTB;
}

QActionGroup* FileOpActs::GetDeleteActions() {
  QActionGroup* actionGroup = new (std::nothrow) QActionGroup(this);
  QList<QAction*> actsList = GetDeleteItemsActions();
  for (auto* pAct: actsList) {
    actionGroup->addAction(pAct);
  }
  return actionGroup;
}

QList<QAction*> FileOpActs::GetDeleteItemsActions() const {
  return {MOVE_TO_TRASHBIN, DELETE_PERMANENTLY, CONFIRM_BEFORE_MOVE_TO_TRASH};
}

QWidget* FileOpActs::GetDeleteItemsToolButton(QWidget* notNullParent) const {
  CHECK_NULLPTR_RETURN_NULLPTR(notNullParent);
  QToolButton* recycleItemsTB = new (std::nothrow) MenuToolButton(GetDeleteItemsActions(),
                                                                  QToolButton::MenuButtonPopup,
                                                                  Qt::ToolButtonStyle::ToolButtonTextUnderIcon,
                                                                  IMAGE_SIZE::TABS_ICON_IN_MENU_48,
                                                                  notNullParent);
  CHECK_NULLPTR_RETURN_NULLPTR(recycleItemsTB);
  recycleItemsTB->setDefaultAction(MOVE_TO_TRASHBIN);
  return recycleItemsTB;
}

QToolBar* FileOpActs::GetCutCopyPasteTb(QWidget* parent) {
  auto* cutCopyPaste = new (std::nothrow) QToolBar{"Copy/Cut/Paste", parent};
  CHECK_NULLPTR_RETURN_NULLPTR(cutCopyPaste);
  cutCopyPaste->setOrientation(Qt::Orientation::Vertical);
  cutCopyPaste->addActions(mFileStructureIntAction.getActionEnumAscendingList());
  cutCopyPaste->setToolButtonStyle(Qt::ToolButtonStyle::ToolButtonTextBesideIcon);
  cutCopyPaste->setIconSize(QSize(IMAGE_SIZE::TABS_ICON_IN_MENU_16, IMAGE_SIZE::TABS_ICON_IN_MENU_16));
  SetLayoutAlightment(cutCopyPaste->layout(), Qt::AlignmentFlag::AlignLeft);
  return cutCopyPaste;
}
