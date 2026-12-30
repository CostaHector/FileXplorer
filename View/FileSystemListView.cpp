#include "FileSystemListView.h"
#include "PublicCheckMacro.h"
#include "FileOpActs.h"
#include "RenameActions.h"
#include "RightClickMenuActions.h"
#include "ViewActions.h"

#include "FileSystemListView.h"
#include "ViewHelper.h"

#include <QDragEnterEvent>
#include <QDragLeaveEvent>
#include <QDragMoveEvent>
#include <QDropEvent>
#include <QListView>
#include <QMouseEvent>
#include <QHeaderView>

FileSystemListView::FileSystemListView(FileSystemModel* fsmModel, QWidget* parent)  //
    : CustomListView{"FILE_SYSTEM_LIST", parent}, _fsModel{fsmModel}                                       //
{
  CHECK_NULLPTR_RETURN_VOID(_fsModel);
  setModel(fsmModel);

  setDragDropMode(QAbstractItemView::DragDrop);
  setAcceptDrops(true);
  setDragEnabled(true);
  setDropIndicatorShown(true);
  setSelectionRectVisible(true);

  PushFrontExclusiveActions(RightClickMenuActions::GetInst().m_actionsList);

  subscribe();
}

void FileSystemListView::subscribe() {
  addAction(RightClickMenuActions::GetInst()._CALC_MD5_ACT);
  addAction(RightClickMenuActions::GetInst()._PROPERTIES);

  addAction(ViewActions::GetInst()._NAVIGATION_PANE);
  addActions(FileOpActs::GetInst().OPEN_AG->actions());

  addActions(FileOpActs::GetInst().m_newFileActs);
  addActions(FileOpActs::GetInst().CUT_COPY_PASTE->actions());
  addActions(FileOpActs::GetInst().FOLDER_MERGE->actions());
  addActions(FileOpActs::GetInst().MOVE_COPY_TO->actions());
  addActions(FileOpActs::GetInst().UNDO_REDO_RIBBONS->actions());

  addActions(RenameActions::GetInst().m_renameActionsList);

  addActions(FileOpActs::GetInst().SELECTION_RIBBONS->actions());
  addActions(FileOpActs::GetInst().GetDeleteItemsActions());

  connect(this, &FileSystemListView::onUseThumbnailAsDecorationRoleChanged, _fsModel, &FileSystemModel::setThumbnailAsDecoration);
}

void FileSystemListView::dropEvent(QDropEvent* event) {
  ViewHelper::dropEventCore(this, _fsModel, event);
}

void FileSystemListView::dragEnterEvent(QDragEnterEvent* event) {
  ViewHelper::dragEnterEventCore(this, _fsModel, event);
}

void FileSystemListView::dragMoveEvent(QDragMoveEvent* event) {
  ViewHelper::dragMoveEventCore(this, _fsModel, event);
}

void FileSystemListView::dragLeaveEvent(QDragLeaveEvent* event) {
  ViewHelper::dragLeaveEventCore(_fsModel, event);
}

void FileSystemListView::keyPressEvent(QKeyEvent* e) {
  CHECK_NULLPTR_RETURN_VOID(e);
  if (ViewHelper::keyPressEventCore(e)) {
    return;
  }
  QListView::keyPressEvent(e);
}

void FileSystemListView::initExclusivePreferenceSetting() {
  CustomListView::m_defaultFlowLeft2Right = false;
  CustomListView::m_defaultViewModeIcon = false;
  CustomListView::m_defaultWrapping = true;
}
