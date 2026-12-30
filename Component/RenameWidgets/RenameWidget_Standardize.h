#ifndef RENAMEWIDGET_STANDARDIZE_H
#define RENAMEWIDGET_STANDARDIZE_H

#include "AdvanceRenamer.h"

class RenameWidget_Standardize : public AdvanceRenamer {
  Q_OBJECT
public:
  using AdvanceRenamer::AdvanceRenamer;

private:
  void initDefaultSwitchSetting() override;
  void InitExtraCommonVariable() override;
  void InitExtraMemberWidget() override;
  QToolBar* InitControlTB() override;
  void initExclusiveSetting() override;
  void extraSubscribe() override;
  QStringList RenameCore(const QStringList& replaceeList) const override;

  QAction* m_reloadVendorNameConvertRulesNow{nullptr};
};

#endif // RENAMEWIDGET_STANDARDIZE_H
