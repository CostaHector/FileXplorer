#include "RenameWidget_Replace.h"
#include "RenameHelper.h"
#include "RenamerKey.h"
#include "Configuration.h"
#include "PublicCheckMacro.h"
#include "PathTool.h"
#include "StringTool.h"

#include <QLineEdit>
#include <algorithm>

#define OLD_STR_DEFAULT_MODE_MAPPING \
    OLD_STR_DEFAULT_MODE_ITEM(LONGEST_COMMON_PREFIX, 0, "longest common prefix")\
    OLD_STR_DEFAULT_MODE_ITEM(KEEP_EMPTY, 1, "keep empty")\
    OLD_STR_DEFAULT_MODE_ITEM(SHORTEST_ONE, 2, "shortest one")\
    OLD_STR_DEFAULT_MODE_ITEM(LONGEST_ONE, 3, "longest one")\

    enum StrReplaceRangeMode{
      OLD_STR_DEFAULT_MODE_BEGIN,
#define OLD_STR_DEFAULT_MODE_ITEM(enumName, enumVal, enumStr) OLD_STR_DEFAULT_MODE_##enumName = enumVal,
      OLD_STR_DEFAULT_MODE_MAPPING
#undef OLD_STR_DEFAULT_MODE_ITEM
          OLD_STR_DEFAULT_MODE_BUTT
    };

bool isStrReplaceRangeModeValid(int oldStrDefaultMode) {
  return OLD_STR_DEFAULT_MODE_BEGIN <= oldStrDefaultMode && oldStrDefaultMode < OLD_STR_DEFAULT_MODE_BUTT;
}

StrReplaceRangeMode GetOldStrDefaultModeFromMemory() {
  bool bOk{false};
  int oldStrDefaultMode = getConfig(RenamerKey::OLD_STR_DEFAULT_MODE_SELECT).toInt(&bOk);
  if (!bOk || !isStrReplaceRangeModeValid(oldStrDefaultMode)) {
    return OLD_STR_DEFAULT_MODE_BEGIN;
  }
  return static_cast<StrReplaceRangeMode>(oldStrDefaultMode);;
}

QToolBar* RenameWidget_Replace::InitControlTB() {
  QToolBar* replaceControl = new (std::nothrow) QToolBar{"replace tb", this};
  CHECK_NULLPTR_RETURN_NULLPTR(replaceControl);
  QLabel* pOldLabel = new (std::nothrow) QLabel{tr("Old:"), replaceControl};
  CHECK_NULLPTR_RETURN_NULLPTR(pOldLabel);
  QLabel* pNewLabel = new (std::nothrow) QLabel{tr("New:"), replaceControl};
  CHECK_NULLPTR_RETURN_NULLPTR(pNewLabel);

  replaceControl->addWidget(pOldLabel);
  replaceControl->addWidget(m_oldStrCB);
  replaceControl->addWidget(pNewLabel);
  replaceControl->addWidget(m_newStrCB);
  replaceControl->addSeparator();
  replaceControl->addWidget(m_strReplaceRangeModeCB);
  replaceControl->addSeparator();
  replaceControl->addWidget(m_caseSensitive);
  replaceControl->addWidget(m_regexCB);
  replaceControl->addWidget(m_nameSeparateExtCB);
  replaceControl->addWidget(m_recursiveCB);
  replaceControl->addSeparator();
  replaceControl->addWidget(m_statusLabel);
  return replaceControl;
}

void RenameWidget_Replace::extraSubscribe() {
  connect(m_oldStrCB, &QComboBox::currentTextChanged, this, &RenameWidget_Replace::OnlyTriggerRenameCore);
  connect(m_newStrCB, &QComboBox::currentTextChanged, this, &RenameWidget_Replace::OnlyTriggerRenameCore);
  connect(m_caseSensitive, &QCheckBox::stateChanged, this, &RenameWidget_Replace::onCaseSensitiveModeChanged);
  connect(m_regexCB, &QCheckBox::stateChanged, this, &RenameWidget_Replace::onRegex);
}

void RenameWidget_Replace::onCaseSensitiveModeChanged(int caseSensitiveState) {
  const bool isCaseSensitive{caseSensitiveState == Qt::Checked};
  setConfig(RenamerKey::REPLACE_CASE_SENSITIVE, isCaseSensitive);
  OnlyTriggerRenameCore();
}

void RenameWidget_Replace::onRegex(const int regexState) {
  const bool isRegexEnabled{regexState == Qt::Checked};
  setConfig(RenamerKey::REGEX_ENABLED, isRegexEnabled);
  OnlyTriggerRenameCore();
}

QString GetOldStrDefault(const QStringList& oldStrList, StrReplaceRangeMode oldStrDefaultMode) {
  switch (oldStrDefaultMode) {
    case OLD_STR_DEFAULT_MODE_LONGEST_COMMON_PREFIX: return PathTool::longestCommonPrefix(oldStrList);
    case OLD_STR_DEFAULT_MODE_KEEP_EMPTY: return "";
    case OLD_STR_DEFAULT_MODE_SHORTEST_ONE:
      return oldStrList.isEmpty() ? "" : *std::min_element(oldStrList.begin(), oldStrList.end(),
                                                           [](const QString& a, const QString& b) { return a.length() < b.length(); });
    case OLD_STR_DEFAULT_MODE_LONGEST_ONE:
      return oldStrList.isEmpty() ? "" : *std::max_element(oldStrList.begin(), oldStrList.end(),
                                                           [](const QString& a, const QString& b) { return a.length() < b.length(); });
    default:
      return "";
  }
}

bool RenameWidget_Replace::UpdateOldStrCbCurrentText() {
  // return false when invalid or unchange
  const int strReplaceRangeMode = m_strReplaceRangeModeCB->currentIndex();
  if (!isStrReplaceRangeModeValid(strReplaceRangeMode)) {
    LOG_E("strReplaceRangeMode[%d] out of range", strReplaceRangeMode);
    return false;
  }
  const StrReplaceRangeMode oldStrMode = static_cast<StrReplaceRangeMode>(strReplaceRangeMode);
  Configuration().setValue(RenamerKey::OLD_STR_DEFAULT_MODE_SELECT.name, oldStrMode);

  const QString beforeOldName = m_oldStrCB->currentText();
  const QString afterOldName = GetOldStrDefault(mNames, oldStrMode);
  if (afterOldName == beforeOldName) {
    return false;
  }

  m_oldStrCB->setCurrentText(afterOldName);
  if (m_newStrCB->isEnabled()) {
    m_newStrCB->setCurrentText(afterOldName);
  }
  return true;
}

void RenameWidget_Replace::onOldStrDefaultModeChanged(int oldStrDefaultMode) {
  if (!UpdateOldStrCbCurrentText()) {
    return;
  }
  OnlyTriggerRenameCore();
}

const QStringList& GetOldStrDefaultModeCandidatesList() {
  static const QStringList candidates{
#define OLD_STR_DEFAULT_MODE_ITEM(enumName, enumVal, enumStr) enumStr,
      OLD_STR_DEFAULT_MODE_MAPPING
#undef OLD_STR_DEFAULT_MODE_ITEM
  };
  return candidates;
}

void RenameWidget_Replace::InitExtraMemberWidget() {
  m_oldStrCB = new (std::nothrow) QComboBox{this};
  CHECK_NULLPTR_RETURN_VOID(m_oldStrCB)
  m_oldStrCB->addItems(MultiLineStr2StrList(RenamerKey::REP_OLD_STR_LIST));
  m_oldStrCB->setFocusPolicy(Qt::FocusPolicy::StrongFocus);
  m_oldStrCB->setSizePolicy(QSizePolicy::Policy::Expanding, QSizePolicy::Policy::Minimum);
  m_oldStrCB->setEditable(true);
  m_oldStrCB->setCompleter(nullptr);  // block auto complete

  m_newStrCB = new (std::nothrow) QComboBox{this};
  CHECK_NULLPTR_RETURN_VOID(m_newStrCB)
  m_newStrCB->addItems(MultiLineStr2StrList(RenamerKey::NEW_STR_LIST));
  m_newStrCB->setFocusPolicy(Qt::FocusPolicy::StrongFocus);
  m_newStrCB->setSizePolicy(QSizePolicy::Policy::Expanding, QSizePolicy::Policy::Minimum);
  m_newStrCB->setEditable(true);
  m_newStrCB->setCompleter(nullptr);

  m_strReplaceRangeModeCB = new (std::nothrow) QComboBox{this};
  {
    CHECK_NULLPTR_RETURN_VOID(m_strReplaceRangeModeCB)
    m_strReplaceRangeModeCB->addItems(GetOldStrDefaultModeCandidatesList());
    m_strReplaceRangeModeCB->setCurrentIndex(GetOldStrDefaultModeFromMemory());
    m_strReplaceRangeModeCB->setFocusPolicy(Qt::FocusPolicy::StrongFocus);
    m_strReplaceRangeModeCB->setSizePolicy(QSizePolicy::Policy::Minimum, QSizePolicy::Policy::Minimum);
    m_strReplaceRangeModeCB->setEditable(false);
  }

  m_caseSensitive = new (std::nothrow) QCheckBox{this};
  CHECK_NULLPTR_RETURN_VOID(m_caseSensitive)
  m_caseSensitive->setIcon(QIcon(":img/NAME_STR_CASE"));
  m_caseSensitive->setToolTip("Distinguish 'A' from 'a' when matching.");
  m_caseSensitive->setChecked(getConfig(RenamerKey::REPLACE_CASE_SENSITIVE).toBool());

  m_regexCB = new (std::nothrow) QCheckBox{tr("Regex"), this};
  CHECK_NULLPTR_RETURN_VOID(m_regexCB)
  m_regexCB->setIcon(QIcon(":img/MATCH_REGEX"));
  m_regexCB->setToolTip("Enable regex");
  m_regexCB->setChecked(getConfig(RenamerKey::REGEX_ENABLED).toBool());
}

void RenameWidget_Replace::initExclusiveSetting() {
  m_statusLabel->setVisible(false);
}

void RenameWidget_Replace::InitDefaultConfigAfterItemsSpecified() {
  // init lineedit only at first time. when lineedit editted by user. lineedit should not init
  UpdateOldStrCbCurrentText();
  if (m_oldStrCB->lineEdit() != nullptr) {
    m_oldStrCB->lineEdit()->selectAll();
  }
  using CURRENT_INDEX_CHANGED_MEMBER_FUNC = void (QComboBox::*)(int);
  connect(m_strReplaceRangeModeCB, (CURRENT_INDEX_CHANGED_MEMBER_FUNC)&QComboBox::currentIndexChanged, this, &RenameWidget_Replace::onOldStrDefaultModeChanged);
}

QStringList RenameWidget_Replace::RenameCore(const QStringList& replaceeList) const {
  const bool isCaseSensitive{m_caseSensitive->checkState() == Qt::CheckState::Checked};

  const QString& oldString = m_oldStrCB->currentText();
  const QString& newString = m_newStrCB->currentText();
  if (m_regexCB->isChecked()) {
    QRegularExpression repRegex = StringTool::GetRegularExpression(oldString);
    if (!repRegex.isValid()) {
      m_statusLabel->ToNotSaved();
      LOG_W("regular expression invalid[%s]", qPrintable(oldString));
      return {};
    }
    m_statusLabel->ToSaved();
    if (!isCaseSensitive) {
      repRegex.setPatternOptions(QRegularExpression::PatternOption::CaseInsensitiveOption);
    }
    return RenameHelper::ReplaceRename(replaceeList, repRegex, newString);
  }
  m_statusLabel->ToSaved();
  return RenameHelper::ReplaceRename(replaceeList, oldString, newString, isCaseSensitive);
}

void RenameWidget_Replace::InitExtraCommonVariable() {
  windowTitleFormat = QString("Replace name string | %1 item(s) under [%2]");
  setWindowTitle(windowTitleFormat);
  setWindowIcon(QIcon(":img/NAME_STR_REPLACER_PATH"));
}

void RenameWidget_Delete::initDefaultSwitchSetting() {
  m_newStrDefault = DefaultSwitchSetting{true, false, false, true};
}

void RenameWidget_Delete::initExclusiveSetting() {
  m_newStrCB->setCurrentText("");
  m_newStrCB->setEnabled(m_newStrDefault.isComponentEnabled());
  m_newStrCB->setHidden(m_newStrDefault.isHidden());
  m_newStrCB->setToolTip("New str is identically equal to empty str");
  RenameWidget_Replace::initExclusiveSetting();
}

void RenameWidget_Delete::InitExtraCommonVariable() {
  windowTitleFormat = "Delete name string | %1 item(s) under [%2]";
  setWindowTitle(windowTitleFormat);
  setWindowIcon(QIcon(":img/NAME_STR_DELETER_PATH"));
}
