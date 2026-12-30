#include "RightClickMenuActions.h"
#include "PublicCheckMacro.h"
#include "ArchiveFilesActions.h"
#include "FileOpActs.h"
#include "RenameActions.h"
#include "ViewActions.h"
#include "SpacerWidget.h"

RightClickMenuActions::RightClickMenuActions(QObject* parent)  //
  : QObject{parent},                                          //
  m_renameMenu{tr("Rename"), nullptr},
  m_newMenu{tr("New"), nullptr},
  m_copyPathMenu{tr("Copy Path"), nullptr},
  m_convertMenu{tr("Convert"), nullptr}
{
  auto& fileInstOp = FileOpActs::GetInst();
  m_actionsList.push_back(ViewActions::GetInst()._SYS_VIDEO_PLAYERS);
  m_actionsList += (fileInstOp.OPEN_AG->actions());
  m_actionsList.push_back(SpacerWidget::NewSeperatorAction(this));

  {
    m_renameMenu.setIcon(QIcon(":img/RENAME"));
    m_renameMenu.addActions(RenameActions::GetInst().m_renameActionsList);
    m_actionsList.push_back(m_renameMenu.menuAction());
  }
  {
    m_newMenu.setIcon(QIcon(":img/NEW_FILE_FOLDER_PATH"));
    m_newMenu.addActions(fileInstOp.m_newFileActs);
    m_actionsList.push_back(m_newMenu.menuAction());
  }

  {
    m_copyPathMenu.setIcon(QIcon(":img/COPY_FULL_PATH"));
    m_copyPathMenu.addActions(fileInstOp.COPY_PATH_AG->actions());
    m_actionsList.push_back(m_copyPathMenu.menuAction());
  }
  {
    m_convertMenu.setIcon(QIcon(":/TopSideToolBar/FILE_CONVERTER"));
    m_convertMenu.addActions(fileInstOp.m_convertFileActs);
    m_actionsList.push_back(m_convertMenu.menuAction());
  }
  m_actionsList.push_back(SpacerWidget::NewSeperatorAction(this));

  m_actionsList += fileInstOp.CUT_COPY_PASTE->actions();
  m_actionsList += fileInstOp.MOVE_COPY_TO->actions();
  m_actionsList += fileInstOp.FOLDER_MERGE->actions();
  m_actionsList.push_back(SpacerWidget::NewSeperatorAction(this));

  m_actionsList += fileInstOp.GetDeleteItemsActions();
  m_actionsList.push_back(SpacerWidget::NewSeperatorAction(this));

  m_actionsList.push_back(g_achiveFilesActions().ARCHIVE_PREVIEW);

  _SEARCH_IN_NET_EXPLORER = new (std::nothrow) QAction(QIcon(":/TopSideToolBar/_SEARCH_IN_NET_EXPLORER"), tr("Search in Net Explorer"));
  CHECK_NULLPTR_RETURN_VOID(_SEARCH_IN_NET_EXPLORER)
  _SEARCH_IN_NET_EXPLORER->setShortcut(QKeySequence(Qt::Key::Key_F1));
  _SEARCH_IN_NET_EXPLORER->setShortcutVisibleInContextMenu(true);
  _SEARCH_IN_NET_EXPLORER->setToolTip(
      QString("<b>%1 (%2)</b><br/>Search selected item file name in default net explorer.").arg(_SEARCH_IN_NET_EXPLORER->text(), _SEARCH_IN_NET_EXPLORER->shortcut().toString()));
  m_actionsList.push_back(_SEARCH_IN_NET_EXPLORER);

  _SEARCH_IN_EVERYTHING = new (std::nothrow) QAction(QIcon(":/TopSideToolBar/_SEARCH_IN_EVERYTHING"), tr("Search in Everything"));
  CHECK_NULLPTR_RETURN_VOID(_SEARCH_IN_EVERYTHING)
  _SEARCH_IN_EVERYTHING->setShortcut(QKeySequence(Qt::Key::Key_F9));
  _SEARCH_IN_EVERYTHING->setShortcutVisibleInContextMenu(true);
  _SEARCH_IN_EVERYTHING->setToolTip(
      QString("<b>%1 (%2)</b><br/>Search selected item file name in everything.").arg(_SEARCH_IN_EVERYTHING->text(), _SEARCH_IN_EVERYTHING->shortcut().toString()));
  m_actionsList.push_back(_SEARCH_IN_EVERYTHING);

  _CALC_MD5_ACT = new (std::nothrow) QAction(QIcon(":img/MD5_FILE_IDENTIFIER_PATH"), tr("MD5"));
  CHECK_NULLPTR_RETURN_VOID(_CALC_MD5_ACT)
  m_actionsList.push_back(_CALC_MD5_ACT);

  _PROPERTIES = new (std::nothrow) QAction(QIcon(":img/PROPERTIES"), tr("Properties"));
  CHECK_NULLPTR_RETURN_VOID(_PROPERTIES)
  _PROPERTIES->setShortcut(QKeySequence(Qt::KeyboardModifier::AltModifier | Qt::Key::Key_Return));
  _PROPERTIES->setShortcutVisibleInContextMenu(true);
  _PROPERTIES->setToolTip(QString("<b>%1 (%2)</b><br/>Show the properties for the selected item(s)").arg(_PROPERTIES->text(), _PROPERTIES->shortcut().toString()));
  m_actionsList.push_back(_PROPERTIES);

  _FORCE_REFRESH_FILESYSTEMMODEL = new (std::nothrow) QAction{QIcon(":img/REFRESH_THIS_PATH"), tr("Refresh")};
  CHECK_NULLPTR_RETURN_VOID(_FORCE_REFRESH_FILESYSTEMMODEL)
  _FORCE_REFRESH_FILESYSTEMMODEL->setShortcut(QKeySequence(Qt::Key::Key_F5));
  _FORCE_REFRESH_FILESYSTEMMODEL->setShortcutVisibleInContextMenu(true);
  _FORCE_REFRESH_FILESYSTEMMODEL->setToolTip(
      QString("<b>%1 (%2)</b><br/>Force refresh file system mode after item change.").arg(_FORCE_REFRESH_FILESYSTEMMODEL->text(), _FORCE_REFRESH_FILESYSTEMMODEL->shortcut().toString()));
  m_actionsList.push_back(_FORCE_REFRESH_FILESYSTEMMODEL);
}

RightClickMenuActions& RightClickMenuActions::GetInst() {
  static RightClickMenuActions inst;
  return inst;
}
