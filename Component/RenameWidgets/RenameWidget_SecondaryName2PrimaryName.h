#ifndef RENAMEWIDGET_SECONDARYNAME2PRIMARYNAME_H
#define RENAMEWIDGET_SECONDARYNAME2PRIMARYNAME_H

#include "AdvanceRenamer.h"
#include <QSpinBox>

class RenameWidget_SecondaryName2PrimaryName : public AdvanceRenamer {
  Q_OBJECT
public:
  using AdvanceRenamer::AdvanceRenamer;
  ~RenameWidget_SecondaryName2PrimaryName();

private:
  void InitExtraCommonVariable() override;
  void InitExtraMemberWidget() override;
  QToolBar* InitControlTB() override;
  void initExclusiveSetting() override;
  void extraSubscribe() override;
  QStringList RenameCore(const QStringList& replaceeList) const override;

  QSpinBox* m_maxWordsSB{nullptr};
  QAction* m_reloadRulesNow{nullptr};
};


#endif // RENAMEWIDGET_SECONDARYNAME2PRIMARYNAME_H
