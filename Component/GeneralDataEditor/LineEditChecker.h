#ifndef LINEEDITCHECKER_H
#define LINEEDITCHECKER_H

#include "GeneralDataType.h"
#include <QLineEdit>

class LineEditChecker : public QLineEdit {
public:
  explicit LineEditChecker(GeneralDataType::Type gDataType, QWidget *parent = nullptr, const QSet<QString>* pLineChecker = nullptr);
  GeneralDataType::Type type() const { return mDataType; }
  virtual QVariant getSetDataEditRoleValue() const { return text(); }
  static LineEditChecker *create(int generalDataType, QWidget *parent);

protected:
  void paintEvent(QPaintEvent* e) override;

private:
  GeneralDataType::Type mDataType;
  const QSet<QString> * const m_pLineChecker{nullptr};
};


#endif // LINEEDITCHECKER_H
