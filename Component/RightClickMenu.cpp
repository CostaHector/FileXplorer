#include "RightClickMenu.h"
#include "ArchiveFilesActions.h"
#include "FileOpActs.h"
#include "RenameActions.h"
#include "ViewActions.h"
#include "RightClickMenuActions.h"
#include "AddableMenu.h"

QList<QAction*> GetRightClickMenuActions(QWidget* parent) {
  CHECK_NULLPTR_RETURN_INT(parent, {});

  auto& fileInstOp = FileOpActs::GetInst();

  QList<QAction*> actions;
  actions.push_back(ViewActions::GetInst()._SYS_VIDEO_PLAYERS);
  actions += fileInstOp.OPEN_AG->actions();
  actions.push_back(NewSeperatorAction(parent));

  {
    QMenu* renameMenu = new QMenu("Rename", parent);
    renameMenu->setIcon(QIcon(":img/RENAME"));
    renameMenu->addActions(RenameActions::GetInst().m_renameActionsList);
    actions.push_back(renameMenu->menuAction());
  }
  {
    QMenu* newMenu = new QMenu("New", parent);
    newMenu->setIcon(QIcon(":img/NEW_FILE_FOLDER_PATH"));
    newMenu->addActions(fileInstOp.m_newFileActs);
    actions.push_back(newMenu->menuAction());
  }
  {
    QMenu* copyPathMenu = new QMenu("Copy Path", parent);
    copyPathMenu->setIcon(QIcon(":img/COPY_FULL_PATH"));
    copyPathMenu->addActions(fileInstOp.COPY_PATH_AG->actions());
    actions.push_back(copyPathMenu->menuAction());
  }
  {
    QMenu* newMenu = new QMenu("Convert", parent);
    newMenu->setIcon(QIcon(":/TopSideToolBar/FILE_CONVERTER"));
    newMenu->addActions(fileInstOp.m_convertFileActs);
    actions.push_back(newMenu->menuAction());
  }
  actions.push_back(NewSeperatorAction(parent));


  actions += fileInstOp.CUT_COPY_PASTE->actions();
  actions += fileInstOp.MOVE_COPY_TO->actions();
  actions += fileInstOp.FOLDER_MERGE->actions();
  actions.push_back(NewSeperatorAction(parent));

  actions += fileInstOp.GetDeleteItemsActions();
  actions.push_back(NewSeperatorAction(parent));

  actions.push_back(g_AchiveFilesActions().ARCHIVE_PREVIEW);
  actions.push_back(g_rightClickActions()._CALC_MD5_ACT);
  actions.push_back(g_rightClickActions()._PROPERTIES);
  actions.push_back(g_rightClickActions()._FORCE_REFRESH_FILESYSTEMMODEL);
  return actions;
}
