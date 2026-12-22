#include "PlainTextEditGeneral.h"
#include "PlainTextEditCommaSeperatedStrList.h"
#include "Logger.h"
#include "RecognizeGuest.h"
#include <QMenu>

PlainTextEditGeneral::PlainTextEditGeneral(GeneralDataType::Type gDataType, QWidget *parent)
  : QPlainTextEdit{parent}
  , mDataType{gDataType} {
  setFocusPolicy(Qt::FocusPolicy::StrongFocus);
  m_translateSelection = new QAction(QIcon{":/TopSideToolBar/LANGUAGE"}, tr("Translate"), this);
  m_translateSelection->setShortcut(QKeySequence(Qt::ControlModifier | Qt::Key_T));
  m_translateSelection->setToolTip(QString{"<b>%1 (%2)</b><br/>Translate for currently selected text into Chinese(zh-cn)"}//
                                     .arg(m_translateSelection->text(), m_translateSelection->shortcut().toString()));
  m_translateSelection->setShortcutContext(Qt::WidgetWithChildrenShortcut);
  addAction(m_translateSelection);

  connect(m_translateSelection, &QAction::triggered, this, [this]() {
    QString text = textCursor().selectedText();
    auto& inst = RecognizeGuest::GetInst();
    inst.PostTranslateText(text);
  });
}

PlainTextEditGeneral *PlainTextEditGeneral::create(int generalDataType, QWidget *parent) {
  GeneralDataType::Type typeE = static_cast<GeneralDataType::Type>(generalDataType);
  if (!GeneralDataType::isPlainTextEditNeededInEditor(typeE)) {
    LOG_E("type[%d] cannot edit in QPlainTextEdit", typeE);
    return nullptr;
  }
  if (typeE == GeneralDataType::COMMA_SEPERATED_STR_LIST) {
    return new PlainTextEditCommaSeperatedStrList{typeE, parent};
  }
  return new PlainTextEditGeneral(typeE, parent);
}

int PlainTextEditGeneral::linesCount(int generalDataType, const QVariant &displayRoleData) {
  GeneralDataType::Type typeE = static_cast<GeneralDataType::Type>(generalDataType);
  if (!GeneralDataType::isPlainTextEditNeededInEditor(typeE)) {
    return -1;
  }
  return displayRoleData.isNull() ? 0 : displayRoleData.toString().count('\n') + 1;
}

void PlainTextEditGeneral::contextMenuEvent(QContextMenuEvent* e) {
  std::unique_ptr<QMenu> pTempMenu{createStandardContextMenu()};
  pTempMenu->insertAction(pTempMenu->actions().value(0, nullptr), m_translateSelection);
  pTempMenu->exec(e->globalPos());
  e->accept();
}