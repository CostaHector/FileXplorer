#include "RenameWidget_Insert.h"
#include "RenamerKey.h"
#include "PublicCheckMacro.h"
#include "RenameHelper.h"

void RenameWidget_Insert::extraSubscribe() {
  connect(insertAtCB, &QComboBox::currentTextChanged, this, &AdvanceRenamer::OnlyTriggerRenameCore);
  connect(insertStrCB, &QComboBox::currentTextChanged, this, &AdvanceRenamer::OnlyTriggerRenameCore);
}

void RenameWidget_Insert::InitExtraMemberWidget() {
  insertStrCB = new (std::nothrow) QComboBox{this};
  CHECK_NULLPTR_RETURN_VOID(insertStrCB)
  insertStrCB->setEditable(true);
  insertStrCB->setCompleter(nullptr);
  insertStrCB->addItems(MultiLineStr2StrList(RenamerKey::INS_OLD_STR_LIST));
  insertStrCB->setFocusPolicy(Qt::FocusPolicy::StrongFocus);
  insertStrCB->setSizePolicy(QSizePolicy::Policy::Expanding, QSizePolicy::Policy::Preferred);

  insertAtCB = new (std::nothrow) QComboBox{this};
  CHECK_NULLPTR_RETURN_VOID(insertAtCB)
  insertAtCB->setEditable(true);
  insertAtCB->setCompleter(nullptr);
  insertAtCB->addItems(MultiLineStr2StrList(RenamerKey::INSERT_INDEXES_LIST));
  insertAtCB->setFocusPolicy(Qt::FocusPolicy::StrongFocus);
  insertAtCB->setSizePolicy(QSizePolicy::Policy::Preferred, QSizePolicy::Policy::Preferred);
}

QStringList RenameWidget_Insert::RenameCore(const QStringList& replaceeList) const {
  const QString insertString = insertStrCB->currentText();
  const QString insertAtStr = insertAtCB->currentText();
  bool isnumeric = false;
  int insertAt = insertAtStr.toInt(&isnumeric);
  if (!isnumeric) {
    LOG_C("Insert index[%s] must be a number", qPrintable(insertAtStr));
    return replaceeList;
  }
  return RenameHelper::InsertRename(replaceeList, insertString, insertAt);
}

void RenameWidget_Insert::InitExtraCommonVariable() {
  windowTitleFormat = QString("Insert name string | %1 item(s) under [%2]");
  setWindowTitle(windowTitleFormat);
  setWindowIcon(QIcon(":img/NAME_STR_INSERTER_PATH"));
}

QToolBar* RenameWidget_Insert::InitControlTB() {
  QToolBar* insertControlTb{new (std::nothrow) QToolBar{tr("Insert string"), this}};
  CHECK_NULLPTR_RETURN_NULLPTR(insertControlTb);
  auto* insertStringLabel = new (std::nothrow) QLabel{tr("Text:"), insertControlTb};
  CHECK_NULLPTR_RETURN_NULLPTR(insertStringLabel);
  auto* insertAtLabel = new (std::nothrow) QLabel{tr("Pos:"), insertControlTb};
  CHECK_NULLPTR_RETURN_NULLPTR(insertAtLabel);

  insertControlTb->addWidget(insertStringLabel);
  insertControlTb->addWidget(insertStrCB);
  insertControlTb->addWidget(insertAtLabel);
  insertControlTb->addWidget(insertAtCB);
  insertControlTb->addSeparator();
  insertControlTb->addWidget(m_nameSeparateExtCB);
  insertControlTb->addWidget(m_recursiveCB);
  insertControlTb->addSeparator();
  return insertControlTb;
}
