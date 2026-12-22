#include "RenameWidget_Numerize.h"
#include "RenamerKey.h"
#include "Configuration.h"
#include "PublicCheckMacro.h"
#include "NotificatorMacro.h"
#include "RenameHelper.h"
#include "ImgReorderDialog.h"

void RenameWidget_Numerize::initExclusiveSetting() {
  m_recursiveCB->setToolTip("Usually we don't suggest user enable numberize file names recursively.");
}

void RenameWidget_Numerize::InitExtraMemberWidget() {
  m_dragToReorderNames = new (std::nothrow) QAction{QIcon{":img/RENAME_REORDER_LISTVIEW"}, tr("Sort by dragging"), this};
  CHECK_NULLPTR_RETURN_VOID(m_dragToReorderNames);
  m_dragToReorderNames->setShortcut(QKeySequence{Qt::Key_F2});
  m_dragToReorderNames->setToolTip(QString{"<b>%1 (%2)</b><br/>Drag-and-drop to reorder name sequence in list view"}.arg(m_dragToReorderNames->text(), m_dragToReorderNames->shortcut().toString()));

  m_completeBaseName = new (std::nothrow) QLineEdit{this};
  CHECK_NULLPTR_RETURN_VOID(m_completeBaseName)
  m_completeBaseName->setClearButtonEnabled(true);

  m_startNo = new (std::nothrow) QComboBox{this}; // "0"
  CHECK_NULLPTR_RETURN_VOID(m_startNo);
  m_startNo->setEditable(true);
  m_startNo->setDuplicatesEnabled(false);
  m_startNo->setToolTip("Starting number for the sequence");
  m_startNo->addItems({"0", "1", "10", "100", "-10", "-100"});

  m_perExtCounterCB = new (std::nothrow) QCheckBox{tr("Per-Ext Counter"), this};
  CHECK_NULLPTR_RETURN_VOID(m_perExtCounterCB);
  m_perExtCounterCB->setToolTip("Count independently for each extension:\n"
                                "When Enabled(by default): Each extension has its own counter. No number if only one file for that extension.\n"
                                "Example 1: base=a, {.jpeg, .jpg} → {a.jpeg, a.jpg}\n"
                                "Example 2: base=a, {.jpeg, .jpeg, .jpg, .jpg} → {a 0.jpeg, a 1.jpeg, a 0.jpg, a 1.jpg}\n"
                                "When Disabled: Shared continuous counter across all extensions.\n"
                                "Example 1: base=a, {.jpeg, .jpg} → {a 0.jpeg, a 1.jpg}\n"
                                "Example 2: base=a, {.jpeg, .jpeg, .jpg, .jpg} → {a 0.jpeg, a 1.jpeg, a 2.jpg, a 3.jpg}\n"
                                );
  const bool perExtCnter{getConfig(RenamerKey::NUMERIAZER_PER_EXT_COUNTER).toBool()};
  m_perExtCounterCB->setChecked(perExtCnter);

  m_numberPattern = new (std::nothrow) QComboBox{this}; // " - %1"
  CHECK_NULLPTR_RETURN_VOID(m_numberPattern)
  m_numberPattern->setEditable(true);
  m_numberPattern->setDuplicatesEnabled(false);
  m_numberPattern->setMaximumWidth(60);
  const QStringList noFormatCandidate{MultiLineStr2StrList(RenamerKey::NUMERIAZER_NO_FORMAT)};
  if (noFormatCandidate.isEmpty()) {
    return;
  }

  int noFormatDefaultIndex = getConfig(RenamerKey::NUMERIAZER_NO_FORMAT_DEFAULT_INDEX).toInt();
  if (noFormatDefaultIndex < 0 || noFormatDefaultIndex >= noFormatCandidate.size()) {
    LOG_W("number pattern[%d] out of bound[%d, %d) fallback to 0", noFormatDefaultIndex, 0, noFormatCandidate.size());
    noFormatDefaultIndex = 0;
  }
  m_numberPattern->addItems(noFormatCandidate);
  m_numberPattern->setCurrentIndex(noFormatDefaultIndex);
}

void RenameWidget_Numerize::InitExtraCommonVariable() {
  windowTitleFormat = "Numerize name string | %1 item(s) under [%2]";
  setWindowTitle(windowTitleFormat);
#ifndef RUNNING_UNIT_TESTS
  setWindowIcon(QIcon(":img/NAME_STR_NUMERIZER_PATH"));
#endif
}

QToolBar* RenameWidget_Numerize::InitControlTB() {
  QToolBar* numerizeControlTb{new (std::nothrow) QToolBar{this}};
  CHECK_NULLPTR_RETURN_NULLPTR(numerizeControlTb);

  numerizeControlTb->addWidget(new (std::nothrow) QLabel{tr("Base:"), numerizeControlTb});
  numerizeControlTb->addWidget(m_completeBaseName);
  numerizeControlTb->addSeparator();
  numerizeControlTb->addWidget(new (std::nothrow) QLabel{tr("Start:"), numerizeControlTb});
  numerizeControlTb->addWidget(m_startNo);
  numerizeControlTb->addSeparator();
  numerizeControlTb->addAction(m_dragToReorderNames);
  numerizeControlTb->addSeparator();
  numerizeControlTb->addWidget(m_perExtCounterCB);
  numerizeControlTb->addSeparator();
  numerizeControlTb->addWidget(new (std::nothrow) QLabel{tr("Format:"), numerizeControlTb});
  numerizeControlTb->addWidget(m_numberPattern);
  numerizeControlTb->addSeparator();
  numerizeControlTb->addWidget(m_nameSeparateExtCB);
  numerizeControlTb->addWidget(m_recursiveCB);
  return numerizeControlTb;
}
void RenameWidget_Numerize::extraSubscribe() {
  connect(m_startNo, &QComboBox::currentTextChanged, this, [this](const QString& startNoStr) -> void {
    bool isNumber = false;
    int startNo = startNoStr.toInt(&isNumber);
    if (!isNumber) {
      LOG_ERR_P("[Abort] Start number str invalid", "[%s] use %d instead", qPrintable(startNoStr), startNo);
      return;
    }
    OnlyTriggerRenameCore();
  });

  connect(m_perExtCounterCB, &QCheckBox::stateChanged, this, [this](int checked) -> void {
    setConfig(RenamerKey::NUMERIAZER_PER_EXT_COUNTER, checked == Qt::Checked);
    OnlyTriggerRenameCore();
  });

  connect(m_numberPattern, &QComboBox::currentTextChanged, this, [this]() -> void {
    int defaultFormateInd = m_numberPattern->currentIndex();
    setConfig(RenamerKey::NUMERIAZER_NO_FORMAT_DEFAULT_INDEX, defaultFormateInd);
    OnlyTriggerRenameCore();
  });

  connect(m_dragToReorderNames, &QAction::triggered, this, &RenameWidget_Numerize::reorderNamesInListView);
}

void RenameWidget_Numerize::InitDefaultConfigAfterItemsSpecified() {
  // init lineedit only at first time. when lineedit editted by user. lineedit should not init
  if (!mNames.isEmpty()) {
    m_completeBaseName->setText(mNames[0]);
    m_completeBaseName->selectAll();
  }
  connect(m_completeBaseName, &QLineEdit::textChanged, this, &RenameWidget_Numerize::OnlyTriggerRenameCore);
}

bool RenameWidget_Numerize::reorderNamesInListView() {
  const QString& baseName = m_completeBaseName->text();
  const int startNoInt = m_startNo->currentText().toInt();
  const QString& namePattern = m_numberPattern->currentText();
  ImgReorderDialog dlg;
  dlg.setImagesToReorder(GetSelectedFilesFullPath(), baseName, startNoInt, namePattern);
  if (ImgReorderDialog::execCore(&dlg) != QDialog::Accepted) {
    LOG_INFO_NP("Cancel", "User cancelled reorder");
    return false;
  }
  const QStringList newNames = dlg.getOrderedNames();
  setNewBaseNames(newNames);
  return true;
}

QStringList RenameWidget_Numerize::RenameCore(const QStringList& replaceeList) const {
  const QStringList& suffixs = mExts;
  const QString& baseName = m_completeBaseName->text();
  const QString& namePattern = m_numberPattern->currentText();
  const bool bUniqueExtCounter = m_perExtCounterCB->isChecked();

  const int startNoInt = m_startNo->currentText().toInt();
  return RenameHelper::NumerizeRename(replaceeList, suffixs, baseName, startNoInt, namePattern, bUniqueExtCounter);
}
