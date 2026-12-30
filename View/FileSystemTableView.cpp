#include "FileSystemTableView.h"
#include "FileOpActs.h"
#include "RenameActions.h"
#include "RightClickMenuActions.h"

#include "ViewActions.h"
#include "ViewHelper.h"
#include <QDragEnterEvent>
#include <QDragLeaveEvent>
#include <QDragMoveEvent>
#include <QDropEvent>
#include <QHeaderView>
#include <QMouseEvent>

FileSystemTableView::FileSystemTableView(FileSystemModel* fsmModel, QWidget* parent) //
  : CustomTableView{"FILE_SYSTEM", parent}
  , _fsModel{fsmModel} { //
  CHECK_NULLPTR_RETURN_VOID(_fsModel);
  setProperty("showBackgroundImageFlag", true);
  PushFrontExclusiveActions(RightClickMenuActions::GetInst().m_actionsList);
  setModel(_fsModel);

  setDragDropMode(QAbstractItemView::DragDrop);
  setAcceptDrops(true);
  setDragEnabled(true);
  setDropIndicatorShown(true);

  subscribe();

  InitTableView();
}

void FileSystemTableView::subscribe() {
  addAction(RightClickMenuActions::GetInst()._CALC_MD5_ACT);
  addAction(RightClickMenuActions::GetInst()._PROPERTIES);

  addAction(ViewActions::GetInst()._NAVIGATION_PANE);
  addAction(ViewActions::GetInst()._SYS_VIDEO_PLAYERS);
  addActions(FileOpActs::GetInst().OPEN_AG->actions());

  addActions(FileOpActs::GetInst().m_newFileActs);
  addActions(FileOpActs::GetInst().CUT_COPY_PASTE->actions());
  addActions(FileOpActs::GetInst().FOLDER_MERGE->actions());
  addActions(FileOpActs::GetInst().MOVE_COPY_TO->actions());
  addActions(FileOpActs::GetInst().UNDO_REDO_RIBBONS->actions());

  addActions(RenameActions::GetInst().m_renameActionsList);

  addAction(FileOpActs::GetInst().COPY_RECORDS);
  addActions(FileOpActs::GetInst().SELECTION_RIBBONS->actions());
  addActions(FileOpActs::GetInst().GetDeleteItemsActions());
}

void FileSystemTableView::initExclusivePreferenceSetting() {
  CustomTableView::m_defaultShowBackgroundImage = true;
}

void FileSystemTableView::dropEvent(QDropEvent* event) {
  ViewHelper::dropEventCore(this, _fsModel, event);
}

void FileSystemTableView::dragEnterEvent(QDragEnterEvent* event) {
  ViewHelper::dragEnterEventCore(this, _fsModel, event);
}

void FileSystemTableView::dragMoveEvent(QDragMoveEvent* event) {
  ViewHelper::dragMoveEventCore(this, _fsModel, event);
}

void FileSystemTableView::dragLeaveEvent(QDragLeaveEvent* event) {
  ViewHelper::dragLeaveEventCore(_fsModel, event);
}

void FileSystemTableView::keyPressEvent(QKeyEvent* e) {
  CHECK_NULLPTR_RETURN_VOID(e);
  if (ViewHelper::keyPressEventCore(e)) {
    return;
  }
  QTableView::keyPressEvent(e);
}

void FileSystemTableView::startDrag(Qt::DropActions supportedActions) {
  ViewHelper::startDragCore(this, supportedActions);
}