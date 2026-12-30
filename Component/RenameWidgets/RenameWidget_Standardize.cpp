#include "RenameWidget_Standardize.h"
#include "FileRenameRulerActions.h"
#include "NameStandardizer.h"
#include "PublicCheckMacro.h"
#include "SpacerWidget.h"

void RenameWidget_Standardize::InitExtraCommonVariable() {
  windowTitleFormat = QString("Standardized Files/Folders Name | %1 item(s) under [%2]");
  setWindowTitle(windowTitleFormat);
  setWindowIcon(QIcon(":img/NAME_RULER"));
}

void RenameWidget_Standardize::InitExtraMemberWidget() {
  m_reloadVendorNameConvertRulesNow = new (std::nothrow) QAction{QIcon(":/JsonEditor/RELOAD_FROM_DISK"), tr("Reload now"), this};
  CHECK_NULLPTR_RETURN_VOID(m_reloadVendorNameConvertRulesNow)
}

void RenameWidget_Standardize::initDefaultSwitchSetting() {
  m_includeRelatedDefault = DefaultSwitchSetting{true, false, false, false};
}

void RenameWidget_Standardize::initExclusiveSetting() {
}

QToolBar* RenameWidget_Standardize::InitControlTB() {
  QToolBar* tb{new (std::nothrow) QToolBar{"Name standardize toolbar", this}};
  CHECK_NULLPTR_RETURN_NULLPTR(tb);
  tb->setToolButtonStyle(Qt::ToolButtonStyle::ToolButtonTextBesideIcon);
  auto& rulerInst = FileRenameRulerActions::GetInst();
  tb->addAction(rulerInst._EDIT_STUDIOS);
  tb->addAction(m_reloadVendorNameConvertRulesNow);
  auto* pSpacer = SpacerWidget::GetSpacerWidget(tb, Qt::Orientation::Horizontal);
  tb->addWidget(pSpacer);
  tb->addWidget(m_nameSeparateExtCB);
  tb->addWidget(m_recursiveCB);
  tb->addSeparator();
  return tb;
}

void RenameWidget_Standardize::extraSubscribe() {
  connect(m_reloadVendorNameConvertRulesNow, &QAction::triggered, this, [this](){
    FileRenameRulerActions::GetInst()._RELOAD_STUDIOS->trigger();
    OnlyTriggerRenameCore();
  });
}

QStringList RenameWidget_Standardize::RenameCore(const QStringList& replaceeList) const {
  QStringList replacedLst;
  replacedLst.reserve(replaceeList.size());
  for (const QString& oldName: replaceeList) {
    replacedLst.push_back(NameStandardizer::StdFileName(oldName));
  }
  return replacedLst;
}
