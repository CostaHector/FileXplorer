#include "LineEditChecker.h"
#include "LineCheckerDisplayEffectHelper.h"
#include "StudiosManager.h"
#include <QPainter>

LineEditChecker *LineEditChecker::create(int generalDataType, QWidget *parent) {
  GeneralDataType::Type typeE = static_cast<GeneralDataType::Type>(generalDataType);
  switch (typeE) {
    case GeneralDataType::Type::LINE_EDIT_VENDOR_CHECKER:
      return new LineEditChecker{typeE, parent, &StudiosManager::getInst().ProStudioMap().stdNameSet};
    default:
      return new LineEditChecker{typeE, parent, nullptr};
  }
}

LineEditChecker::LineEditChecker(GeneralDataType::Type gDataType, QWidget *parent, const QSet<QString>* pLineChecker)
  : QLineEdit{parent}, mDataType{gDataType}, m_pLineChecker{pLineChecker} {
}

void LineEditChecker::paintEvent(QPaintEvent* e) {
  QLineEdit::paintEvent(e);                 // 正常绘制文本/光标/选中/边框
  if (m_pLineChecker == nullptr) {
    return;
  }
  QPainter p(this);
  LineCheckerDisplayEffectHelper::paintLineEditInEditor(this, p, *m_pLineChecker);
}