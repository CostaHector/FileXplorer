#ifndef RENAMEWIDGET_CONSECUTIVEFILENO_H
#define RENAMEWIDGET_CONSECUTIVEFILENO_H

#include "AdvanceRenamer.h"
#include <QLineEdit>

class RenameWidget_ConsecutiveFileNo : public AdvanceRenamer {
  Q_OBJECT
 public:
  using AdvanceRenamer::AdvanceRenamer;

 private:
  void initDefaultSwitchSetting() override;
  void initExclusiveSetting() override;
  void InitExtraCommonVariable() override;
  void InitExtraMemberWidget() override;
  QToolBar* InitControlTB() override;
  void extraSubscribe() override;
  QStringList RenameCore(const QStringList& replaceeList) const override;

  QLineEdit* m_fileNoStartIndex{nullptr};
};

#endif  // RENAMEWIDGET_CONSECUTIVEFILENO_H
