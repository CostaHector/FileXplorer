#include "RenameWidget_ConsecutiveFileNo.h"
#include "ToConsecutiveFileNameNo.h"
#include "NotificatorMacro.h"
#include "PublicCheckMacro.h"

RenameWidget_ConsecutiveFileNo::RenameWidget_ConsecutiveFileNo(QWidget* parent)  //
    : AdvanceRenamer(parent)                                                     //
{ }

void RenameWidget_ConsecutiveFileNo::initExclusiveSetting() {
  m_nameExtIndependent->setEnabled(false);
  m_nameExtIndependent->setCheckState(Qt::CheckState::Unchecked);
  m_recursiveCB->setEnabled(false);
  m_recursiveCB->setCheckState(Qt::CheckState::Unchecked);
}

QStringList RenameWidget_ConsecutiveFileNo::RenameCore(const QStringList& replaceeList) const {
  if (replaceeList.isEmpty()) {
    return replaceeList;
  }
  const QString& startNoStr = m_fileNoStartIndex->text();
  bool isnumeric = false;
  int startNo = startNoStr.toInt(&isnumeric);
  if (!isnumeric) {
    LOG_CRIT_NP("Start no must be a number", startNoStr);
    return replaceeList;
  }
  return ToConsecutiveFileNameNo(startNo)(replaceeList);
}

void RenameWidget_ConsecutiveFileNo::InitExtraMemberWidget() {
  m_fileNoStartIndex = new (std::nothrow) QLineEdit{"0", this};
  CHECK_NULLPTR_RETURN_VOID(m_fileNoStartIndex)
}

void RenameWidget_ConsecutiveFileNo::InitExtraCommonVariable() {
  windowTitleFormat = "Consecutive file number | %1 item(s) under [%2]";
  setWindowTitle(windowTitleFormat);
}

QToolBar* RenameWidget_ConsecutiveFileNo::InitControlTB() {
  QToolBar* consecutiveControlTb = new (std::nothrow) QToolBar{"Consecutive file no", this};
  CHECK_NULLPTR_RETURN_NULLPTR(consecutiveControlTb);
  auto* startNoLabel = new (std::nothrow) QLabel{tr("Start no.:"), consecutiveControlTb};
  CHECK_NULLPTR_RETURN_NULLPTR(startNoLabel);
  consecutiveControlTb->addWidget(startNoLabel);
  consecutiveControlTb->addWidget(m_fileNoStartIndex);
  return consecutiveControlTb;
}

void RenameWidget_ConsecutiveFileNo::extraSubscribe() {  //
  connect(m_fileNoStartIndex, &QLineEdit::textEdited, this, &AdvanceRenamer::OnlyTriggerRenameCore);
}
