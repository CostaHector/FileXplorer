#include "RightClickMenuActions.h"
#include "PublicCheckMacro.h"

RightClickMenuActions::RightClickMenuActions(QObject* parent)  //
  : QObject{parent}                                          //
{
  _SEARCH_IN_NET_EXPLORER = new (std::nothrow) QAction(QIcon(":/TopSideToolBar/_SEARCH_IN_NET_EXPLORER"), tr("Search in Net Explorer"));
  CHECK_NULLPTR_RETURN_VOID(_SEARCH_IN_NET_EXPLORER)
  _SEARCH_IN_NET_EXPLORER->setShortcut(QKeySequence(Qt::Key::Key_F1));
  _SEARCH_IN_NET_EXPLORER->setShortcutVisibleInContextMenu(true);
  _SEARCH_IN_NET_EXPLORER->setToolTip(
      QString("<b>%1 (%2)</b><br/>Search selected item file name in default net explorer.").arg(_SEARCH_IN_NET_EXPLORER->text(), _SEARCH_IN_NET_EXPLORER->shortcut().toString()));

  _SEARCH_IN_EVERYTHING = new (std::nothrow) QAction(QIcon(":/TopSideToolBar/_SEARCH_IN_EVERYTHING"), tr("Search in Everything"));
  CHECK_NULLPTR_RETURN_VOID(_SEARCH_IN_EVERYTHING)
  _SEARCH_IN_EVERYTHING->setShortcut(QKeySequence(Qt::Key::Key_F9));
  _SEARCH_IN_EVERYTHING->setShortcutVisibleInContextMenu(true);
  _SEARCH_IN_EVERYTHING->setToolTip(
      QString("<b>%1 (%2)</b><br/>Search selected item file name in everything.").arg(_SEARCH_IN_EVERYTHING->text(), _SEARCH_IN_EVERYTHING->shortcut().toString()));

  _CALC_MD5_ACT = new (std::nothrow) QAction(QIcon(":img/MD5_FILE_IDENTIFIER_PATH"), tr("MD5"));
  CHECK_NULLPTR_RETURN_VOID(_CALC_MD5_ACT)

  _PROPERTIES = new (std::nothrow) QAction(QIcon(":img/PROPERTIES"), tr("Properties"));
  CHECK_NULLPTR_RETURN_VOID(_PROPERTIES)
  _PROPERTIES->setShortcut(QKeySequence(Qt::KeyboardModifier::AltModifier | Qt::Key::Key_Return));
  _PROPERTIES->setShortcutVisibleInContextMenu(true);
  _PROPERTIES->setToolTip(QString("<b>%1 (%2)</b><br/>Show the properties for the selected item(s)").arg(_PROPERTIES->text(), _PROPERTIES->shortcut().toString()));

  _FORCE_REFRESH_FILESYSTEMMODEL = new (std::nothrow) QAction{QIcon(":img/REFRESH_THIS_PATH"), tr("Refresh")};
  CHECK_NULLPTR_RETURN_VOID(_FORCE_REFRESH_FILESYSTEMMODEL)
  _FORCE_REFRESH_FILESYSTEMMODEL->setShortcut(QKeySequence(Qt::Key::Key_F5));
  _FORCE_REFRESH_FILESYSTEMMODEL->setShortcutVisibleInContextMenu(true);
  _FORCE_REFRESH_FILESYSTEMMODEL->setToolTip(
      QString("<b>%1 (%2)</b><br/>Force refresh file system mode after item change.").arg(_FORCE_REFRESH_FILESYSTEMMODEL->text(), _FORCE_REFRESH_FILESYSTEMMODEL->shortcut().toString()));
}

RightClickMenuActions& g_rightClickActions() {
  static RightClickMenuActions rightClickActions;
  return rightClickActions;
}
