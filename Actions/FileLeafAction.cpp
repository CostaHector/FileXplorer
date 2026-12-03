#include "FileLeafAction.h"
#include "PublicCheckMacro.h"
#include "MemoryKey.h"
#include "Configuration.h"
#include "ImageTool.h"
#include <QMenu>

FileLeafActions& FileLeafActions::GetInst() {
  static FileLeafActions inst;
  return inst;
}

FileLeafActions::FileLeafActions(QObject* parent) : QObject(parent) {
  _SETTINGS = new (std::nothrow) QAction{QIcon(":img/SETTINGS"), tr("Settings"), this};
  CHECK_NULLPTR_RETURN_VOID(_SETTINGS);
  _SETTINGS->setCheckable(true);
  _SETTINGS->setShortcutVisibleInContextMenu(true);
  _SETTINGS->setToolTip(QString("<b>%1 (%2)</b><br/> Show Preference Settings Window.").arg(_SETTINGS->text(), _SETTINGS->shortcut().toString()));

  _PWD_BOOK = new (std::nothrow) QAction{QIcon(":/pwd/app/PASSWORD_BOOK"), tr("Password Book"), this};
  CHECK_NULLPTR_RETURN_VOID(_PWD_BOOK);
  _PWD_BOOK->setCheckable(true);
  _PWD_BOOK->setShortcutVisibleInContextMenu(true);
  _PWD_BOOK->setToolTip(QString("<b>%1 (%2)</b><br/> Show Password book.").arg(_PWD_BOOK->text(), _PWD_BOOK->shortcut().toString()));

  _PWD_BOOK_SERVER = new (std::nothrow) QAction{QIcon(":/pwd/app/PASSWORD_BOOK_SERVER"), tr("Password Book Server"), this};
  CHECK_NULLPTR_RETURN_VOID(_PWD_BOOK_SERVER);
  _PWD_BOOK_SERVER->setCheckable(true);
  _PWD_BOOK_SERVER->setChecked(false);
  _PWD_BOOK_SERVER->setToolTip(QString{"<b>%1 (%2)</b><br/>Browse the password book in your default browser."}
                                 .arg(_PWD_BOOK_SERVER->text(), _PWD_BOOK_SERVER->shortcut().toString()));

  _ABOUT_FILE_EXPLORER = new (std::nothrow) QAction{QIcon(":/TopSideToolBar/ABOUT"), tr("About")};
  CHECK_NULLPTR_RETURN_VOID(_ABOUT_FILE_EXPLORER);

  _LANUAGE = new (std::nothrow) QAction{QIcon(":/TopSideToolBar/LANGUAGE"), "语言/Language", this};
  CHECK_NULLPTR_RETURN_VOID(_LANUAGE);
  _LANUAGE->setCheckable(true);
  _LANUAGE->setChecked(getConfig(MemoryKey::LANGUAGE_ZH_CN).toBool());
  _LANUAGE->setToolTip("Toggle language between 中文(Chinese) and English, by default: English");

  _CPU_MEMORY_USAGE_MONITOR = new (std::nothrow) QAction{QIcon(":/TopSideToolBar/USAGE_MONITOR"), tr("Usage Monitor"), this};
  CHECK_NULLPTR_RETURN_VOID(_CPU_MEMORY_USAGE_MONITOR);
  _CPU_MEMORY_USAGE_MONITOR->setCheckable(true);
  _CPU_MEMORY_USAGE_MONITOR->setChecked(false);

  _DISK_INFO_TREND_VIEWER = new (std::nothrow) QAction{QIcon(":/TopSideToolBar/DISK_INFO_TREND_VIEWER"), tr("DiskInfo Trend Viewer"), this};
  CHECK_NULLPTR_RETURN_VOID(_DISK_INFO_TREND_VIEWER);

  _ADD_THIS_PROGRAM_TO_SYSTEM_CONTEXT_MENU = new (std::nothrow) QAction{QIcon(":/TopSideToolBar/CONTEXT_MENU_ADD_THIS_PROGRAM"), tr("Add"), this};
  CHECK_NULLPTR_RETURN_VOID(_ADD_THIS_PROGRAM_TO_SYSTEM_CONTEXT_MENU);
  _ADD_THIS_PROGRAM_TO_SYSTEM_CONTEXT_MENU->setToolTip("Add this program to system context menu");

  _RMV_THIS_PROGRAM_FROM_SYSTEM_CONTEXT_MENU = new (std::nothrow) QAction{QIcon(":/TopSideToolBar/CONTEXT_MENU_RMV_THIS_PROGRAM"), tr("Remove"), this};
  CHECK_NULLPTR_RETURN_VOID(_RMV_THIS_PROGRAM_FROM_SYSTEM_CONTEXT_MENU);
  _RMV_THIS_PROGRAM_FROM_SYSTEM_CONTEXT_MENU->setToolTip("Remove this program from system context menu");
}

QToolButton* FileLeafActions::GetSystemContextMenu(QWidget* parent) {
  QMenu* addOrRemoveMenu = new (std::nothrow) QMenu{parent};
  CHECK_NULLPTR_RETURN_NULLPTR(addOrRemoveMenu)
  addOrRemoveMenu->addAction(_ADD_THIS_PROGRAM_TO_SYSTEM_CONTEXT_MENU);
  addOrRemoveMenu->addAction(_RMV_THIS_PROGRAM_FROM_SYSTEM_CONTEXT_MENU);
  addOrRemoveMenu->setToolTipsVisible(true);

  auto* systemContextMenuTb = new (std::nothrow) QToolButton{parent};
  CHECK_NULLPTR_RETURN_NULLPTR(systemContextMenuTb)
  systemContextMenuTb->setText(tr("System Menu"));
  systemContextMenuTb->setIcon(QIcon(":/TopSideToolBar/CONTEXT_MENU_SYSTEM"));
  systemContextMenuTb->setToolButtonStyle(Qt::ToolButtonStyle::ToolButtonTextUnderIcon);
  systemContextMenuTb->setToolTip("Add/Remove System Context Menu");
  systemContextMenuTb->setMenu(addOrRemoveMenu);
  systemContextMenuTb->setPopupMode(QToolButton::ToolButtonPopupMode::InstantPopup);
  systemContextMenuTb->setIconSize(QSize{IMAGE_SIZE::TABS_ICON_IN_MENU_48, IMAGE_SIZE::TABS_ICON_IN_MENU_48});
  return systemContextMenuTb;
}
