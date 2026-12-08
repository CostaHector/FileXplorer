#ifndef RENAMEWIDGET_INSERT_H
#define RENAMEWIDGET_INSERT_H
#include "AdvanceRenamer.h"
#include <QComboBox>

class RenameWidget_Insert : public AdvanceRenamer {
  Q_OBJECT
 public:
  using AdvanceRenamer::AdvanceRenamer;

 private:
  void InitExtraCommonVariable() override;
  QToolBar* InitControlTB() override;
  void extraSubscribe() override;
  void InitExtraMemberWidget() override;
  QStringList RenameCore(const QStringList& replaceeList) const override;

  QComboBox* insertStrCB{nullptr};
  QComboBox* insertAtCB{nullptr};
};

#endif  // RENAMEWIDGET_INSERT_H
