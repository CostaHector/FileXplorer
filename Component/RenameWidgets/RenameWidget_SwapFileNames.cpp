#include "RenameWidget_SwapFileNames.h"
#include "PublicCheckMacro.h"

void RenameWidget_SwapFileNames::initDefaultSwitchSetting() {
  m_nameSeparateExtDefault = DefaultSwitchSetting{true, true, false, false};
  m_recursiveDefault = DefaultSwitchSetting{true, false, false, false};
  m_includeRelatedDefault = DefaultSwitchSetting{true, false, false, false};
}

void RenameWidget_SwapFileNames::initExclusiveSetting() {
}

void RenameWidget_SwapFileNames::InitExtraCommonVariable() {
  windowTitleFormat = "Reverse file names | %1 item(s) under [%2]";
  setWindowTitle(windowTitleFormat);
}

QToolBar* RenameWidget_SwapFileNames::InitControlTB() {
  QToolBar* reverseLstTb{new (std::nothrow) QToolBar{tr("Reverse Name Order"), this}};
  CHECK_NULLPTR_RETURN_NULLPTR(reverseLstTb);
  QLabel* reverseLstLabel = new (std::nothrow) QLabel{tr("Reverse Order"), reverseLstTb};
  CHECK_NULLPTR_RETURN_NULLPTR(reverseLstLabel);
  reverseLstLabel->setToolTip("Reverse the sequence of selected file names.\n"
                                 "Example: a, b, c → c, b, a\n"
                                 "With two items, it swaps them.");

  reverseLstTb->addWidget(reverseLstLabel);
  reverseLstTb->addSeparator();
  reverseLstTb->addWidget(m_recursiveCB);
  reverseLstTb->addWidget(m_nameSeparateExtCB);
  return reverseLstTb;
}

QStringList RenameWidget_SwapFileNames::RenameCore(const QStringList& replaceeList) const {
  if (replaceeList.isEmpty()) {
    return replaceeList;
  }
  QStringList replacedList{replaceeList.crbegin(), replaceeList.crend()};
  for (auto& name : replacedList) {
    name += ' ';
  }
  return replacedList;
}
