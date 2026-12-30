#include "RenameWidget_ArrangeSection.h"
#include "NotificatorMacro.h"
#include "PublicCheckMacro.h"
#include "RenamerKey.h"
#include "Configuration.h"
#include "NameSectionArrange.h"

void RenameWidget_ArrangeSection::initDefaultSwitchSetting() {
  m_nameSeparateExtDefault = DefaultSwitchSetting{true, true, false, false};
  m_statusDefault = DefaultSwitchSetting{true, false, true, false};
}

void RenameWidget_ArrangeSection::initExclusiveSetting() {
}

auto RenameWidget_ArrangeSection::extraSubscribe() -> void {
  connect(_CHOP_POSTFIX, &QAction::toggled, this, [this](const bool bChopPostfix) {
    Configuration().setValue(RenamerKey::CHOP_POSTFIX_ENABLED.name, bChopPostfix);
    AdvanceRenamer::OnlyTriggerRenameCore();
  });
  connect(_SWAP_SECTION_AT_2_INDEXES, &QAction::toggled, this, &AdvanceRenamer::OnlyTriggerRenameCore);
  connect(_SECTIONS_USED_TO_JOIN, &QAction::toggled, this, &AdvanceRenamer::OnlyTriggerRenameCore);
  connect(m_swap2Index, &QComboBox::currentTextChanged, this, &AdvanceRenamer::OnlyTriggerRenameCore);
  connect(m_sectionsUsedToJoin, &QComboBox::currentTextChanged, this, &AdvanceRenamer::OnlyTriggerRenameCore);
  connect(m_recordWasted, &QCheckBox::stateChanged, this, &AdvanceRenamer::OnlyTriggerRenameCore);
}

auto RenameWidget_ArrangeSection::InitExtraMemberWidget() -> void {
  _CHOP_POSTFIX = new (std::nothrow) QAction{tr("Strip Suffixes"), this};
  CHECK_NULLPTR_RETURN_VOID(_CHOP_POSTFIX);
  // "开启后, 分段前先去除日期/分辨率/编号等后缀, 后续合并分段时再加上前面去除的后缀"
  _CHOP_POSTFIX->setToolTip("When enabled, suffixes like date, resolution, or numbering are removed before splitting, "
                            "then reattached after merging sections.");
  _CHOP_POSTFIX->setCheckable(true);
  _CHOP_POSTFIX->setChecked(getConfig(RenamerKey::CHOP_POSTFIX_ENABLED).toBool());

  _SWAP_SECTION_AT_2_INDEXES = new (std::nothrow) QAction{tr("Swap 2 sections:"), this};
  CHECK_NULLPTR_RETURN_VOID(_SWAP_SECTION_AT_2_INDEXES)
  _SWAP_SECTION_AT_2_INDEXES->setCheckable(true);
  _SWAP_SECTION_AT_2_INDEXES->setChecked(true);

  _SECTIONS_USED_TO_JOIN = new (std::nothrow) QAction{tr("Arrange sections:"), this}; // 指定分段顺序
  CHECK_NULLPTR_RETURN_VOID(_SECTIONS_USED_TO_JOIN)
  _SECTIONS_USED_TO_JOIN->setCheckable(true);
  _SECTIONS_USED_TO_JOIN->setChecked(false);

  _ARRANGE_SECTION_AG = new (std::nothrow) QActionGroup{this};
  CHECK_NULLPTR_RETURN_VOID(_ARRANGE_SECTION_AG)
  _ARRANGE_SECTION_AG->addAction(_SWAP_SECTION_AT_2_INDEXES);
  _ARRANGE_SECTION_AG->addAction(_SECTIONS_USED_TO_JOIN);
  _ARRANGE_SECTION_AG->setExclusionPolicy(QActionGroup::ExclusionPolicy::Exclusive);

  m_swap2Index = new (std::nothrow) QComboBox{this};
  CHECK_NULLPTR_RETURN_VOID(m_swap2Index)
  m_swap2Index->setEditable(true);
  m_swap2Index->setCompleter(nullptr);
  m_swap2Index->setInsertPolicy(QComboBox::InsertPolicy::InsertAtTop);
  m_swap2Index->setToolTip("Section at two indexes will be swapped");
  m_swap2Index->setSizePolicy(QSizePolicy::Policy::Expanding, QSizePolicy::Policy::Preferred);
  const QString& defaultUserInput = getConfig(RenamerKey::ARRANGE_SECTION_INDEX).toString();
  m_swap2Index->addItem(defaultUserInput);
  m_swap2Index->addItems(NameSectionArrange::SWAP_INDEX_FREQ);

  m_sectionsUsedToJoin = new (std::nothrow) QComboBox{this};
  CHECK_NULLPTR_RETURN_VOID(m_sectionsUsedToJoin)
  m_sectionsUsedToJoin->setEditable(true);
  m_sectionsUsedToJoin->setCompleter(nullptr);
  m_sectionsUsedToJoin->setInsertPolicy(QComboBox::InsertPolicy::InsertAtTop);
  m_sectionsUsedToJoin->setToolTip("Section will be joined with user input sequence");
  m_sectionsUsedToJoin->setSizePolicy(QSizePolicy::Policy::Expanding, QSizePolicy::Policy::Preferred);
  m_sectionsUsedToJoin->addItem("0123456789");

  m_recordWasted = new (std::nothrow) QCheckBox{tr("Record section wasted"), this};
  CHECK_NULLPTR_RETURN_VOID(m_recordWasted)
  m_recordWasted->setCheckable(true);
  m_recordWasted->setChecked(true);
  m_recordWasted->setToolTip("If some section(s) is wasted, record it.");
}

QStringList RenameWidget_ArrangeSection::RenameCore(const QStringList& replaceeList) const {
  const bool bChopPostFix = _CHOP_POSTFIX->isChecked();
  NameSectionArrange nsa;

  const bool bRecordWasted = m_recordWasted->isChecked();
  QList<int> sortedSequenceIndex;
  if (_SWAP_SECTION_AT_2_INDEXES->isChecked()) {
    if (!SubscriptsStr2Int(m_swap2Index->currentText(), sortedSequenceIndex)) {
      LOG_W("Swapped 2 indexes[%s] invalid, not number element find", qPrintable(m_sectionsUsedToJoin->currentText()));
      m_statusLabel->ToNotSaved();
      return {};
    }
    if (sortedSequenceIndex.size() != 2) {
      LOG_W("Swapped 2 indexes[%s] invalid must 2 number but [%d] number(s) in factor", qPrintable(m_sectionsUsedToJoin->currentText()), sortedSequenceIndex.size());
      m_statusLabel->ToNotSaved();
      return {};
    }
    setConfig(RenamerKey::ARRANGE_SECTION_INDEX, m_swap2Index->currentText());
    nsa = NameSectionArrange(sortedSequenceIndex.front(), sortedSequenceIndex.back(), bRecordWasted, bChopPostFix);
  } else if (_SECTIONS_USED_TO_JOIN->isChecked()) {
    if (!SubscriptsDigitChar2Int(m_sectionsUsedToJoin->currentText(), sortedSequenceIndex)) {
      LOG_W("Sorted arrange indexes[%s] invalid", qPrintable(m_sectionsUsedToJoin->currentText()));
      m_statusLabel->ToNotSaved();
      return {};
    }
    nsa = NameSectionArrange(sortedSequenceIndex, bRecordWasted, bChopPostFix);
  } else {
    LOG_W("Section arrange method not found");
    m_statusLabel->ToNotSaved();
    return {};
  }

  m_statusLabel->ToSaved();

  const QStringList& newNames = nsa.BatchSwapper(replaceeList);
  if (bRecordWasted && nsa.HasWasted()) {
    const QString& wastedNames = nsa.GetWastedNames();
    LOG_WARN_NP("wasted section found as follows:", wastedNames);
  }
  return newNames;
}

void RenameWidget_ArrangeSection::InitExtraCommonVariable() {
  windowTitleFormat = "Arrange section sequence | %1 item(s) under [%2]";
  setWindowTitle(windowTitleFormat);
  setWindowIcon(QIcon(":img/NAME_SECTIONS_ARRANGE"));
}

QToolBar* RenameWidget_ArrangeSection::InitControlTB() {
  QToolBar* arrangeControlTb{new (std::nothrow) QToolBar{"section arrange", this}};
  CHECK_NULLPTR_RETURN_NULLPTR(arrangeControlTb);
  arrangeControlTb->addAction(_CHOP_POSTFIX);
  arrangeControlTb->addSeparator();
  arrangeControlTb->addAction(_SWAP_SECTION_AT_2_INDEXES);
  arrangeControlTb->addWidget(m_swap2Index);
  arrangeControlTb->addSeparator();
  arrangeControlTb->addAction(_SECTIONS_USED_TO_JOIN);
  arrangeControlTb->addWidget(m_sectionsUsedToJoin);
  arrangeControlTb->addSeparator();
  arrangeControlTb->addWidget(m_recordWasted);
  arrangeControlTb->addSeparator();
  arrangeControlTb->addWidget(m_recursiveCB);
  arrangeControlTb->addWidget(m_nameSeparateExtCB);
  arrangeControlTb->addWidget(m_statusLabel);
  return arrangeControlTb;
}
