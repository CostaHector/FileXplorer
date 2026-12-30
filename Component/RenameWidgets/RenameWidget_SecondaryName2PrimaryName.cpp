#include "RenameWidget_SecondaryName2PrimaryName.h"
#include "PublicCheckMacro.h"
#include "RenameHelper.h"
#include "CastAliasManager.h"
#include "FileRenameRulerActions.h"
#include "Configuration.h"
#include "RenamerKey.h"

RenameWidget_SecondaryName2PrimaryName::~RenameWidget_SecondaryName2PrimaryName() {
  setConfig(RenamerKey::MIN_WORDS_COUNT_IN_A_NAME, m_minWordsSB->value());
  setConfig(RenamerKey::MAX_WORDS_COUNT_IN_A_NAME, m_maxWordsSB->value());
}

void RenameWidget_SecondaryName2PrimaryName::InitExtraCommonVariable() {
  windowTitleFormat = QString("Secondary name -> primary name | %1 item(s) under [%2]");
  setWindowTitle(windowTitleFormat);
  setWindowIcon(QIcon(":img/NAME_STR_SECONDARY2PRIMARY"));
}

void RenameWidget_SecondaryName2PrimaryName::InitExtraMemberWidget() {
  m_minWordsSB = new (std::nothrow) QSpinBox{this};
  CHECK_NULLPTR_RETURN_VOID(m_minWordsSB)
  m_minWordsSB->setRange(1, 4);
  // MAX_WORDS_COUNT_IN_A_NAME
  const int defaultMinValue = getConfig(RenamerKey::MIN_WORDS_COUNT_IN_A_NAME).toInt();
  m_minWordsSB->setValue(defaultMinValue);
  m_minWordsSB->setToolTip("Minimum number of words to match in a name");
  m_minWordsSB->setSizePolicy(QSizePolicy::Policy::Expanding, QSizePolicy::Policy::Preferred);

  m_maxWordsSB = new (std::nothrow) QSpinBox{this};
  CHECK_NULLPTR_RETURN_VOID(m_maxWordsSB)
  m_maxWordsSB->setRange(1, 4);
  // MAX_WORDS_COUNT_IN_A_NAME
  const int defaultMaxValue = getConfig(RenamerKey::MAX_WORDS_COUNT_IN_A_NAME).toInt();
  m_maxWordsSB->setValue(defaultMaxValue);
  m_maxWordsSB->setToolTip("Maximum number of words to match in a name");
  m_maxWordsSB->setSizePolicy(QSizePolicy::Policy::Expanding, QSizePolicy::Policy::Preferred);

  m_reloadActorAliasRulesNow = new (std::nothrow) QAction{QIcon(":/JsonEditor/RELOAD_FROM_DISK"), tr("Reload now"), this};
  CHECK_NULLPTR_RETURN_VOID(m_reloadActorAliasRulesNow)
}

void RenameWidget_SecondaryName2PrimaryName::initDefaultSwitchSetting() {
  m_nameSeparateExtDefault = DefaultSwitchSetting{true, true, false, false};
}

void RenameWidget_SecondaryName2PrimaryName::initExclusiveSetting() {
}

QToolBar* RenameWidget_SecondaryName2PrimaryName::InitControlTB() {
  QToolBar* tb{new (std::nothrow) QToolBar{"Secondary name convert toolbar", this}};
  CHECK_NULLPTR_RETURN_NULLPTR(tb);
  tb->setToolButtonStyle(Qt::ToolButtonStyle::ToolButtonTextBesideIcon);
  tb->addWidget(new (std::nothrow) QLabel{tr("Min words:"), tb});
  tb->addWidget(m_minWordsSB);
  tb->addWidget(new (std::nothrow) QLabel{tr("Max words:"), tb});
  tb->addWidget(m_maxWordsSB);
  tb->addSeparator();
  auto& rulerInst = FileRenameRulerActions::GetInst();
  tb->addAction(rulerInst._EDIT_ACTORS_ALIAS);
  tb->addAction(m_reloadActorAliasRulesNow);
  tb->addWidget(m_nameSeparateExtCB);
  tb->addWidget(m_recursiveCB);
  tb->addSeparator();
  return tb;
}

void RenameWidget_SecondaryName2PrimaryName::extraSubscribe() {
  connect(m_minWordsSB, QOverload<int>::of(&QSpinBox::valueChanged), this, &AdvanceRenamer::OnlyTriggerRenameCore);
  connect(m_maxWordsSB, QOverload<int>::of(&QSpinBox::valueChanged), this, &AdvanceRenamer::OnlyTriggerRenameCore);
  connect(m_reloadActorAliasRulesNow, &QAction::triggered, this, [this](){
    FileRenameRulerActions::GetInst()._RELOAD_ACTORS_ALIAS->trigger();
    OnlyTriggerRenameCore();
  });
}

QStringList RenameWidget_SecondaryName2PrimaryName::RenameCore(const QStringList& replaceeList) const {
  const CastAliasManager& castAliasMgr = CastAliasManager::getInst();
  return RenameHelper::ReplaceSecondaryNameByPrimaryName(replaceeList, m_minWordsSB->value(), m_maxWordsSB->value(), castAliasMgr.data());
}
