#ifndef RENAMEWIDGET_PREPENDPARENTFOLDERNAME_H
#define RENAMEWIDGET_PREPENDPARENTFOLDERNAME_H

#include "AdvanceRenamer.h"
class RenameWidget_PrependParentFolderName : public AdvanceRenamer {
 public:
  using AdvanceRenamer::AdvanceRenamer;

 private:
  void initDefaultSwitchSetting() override;
  void initExclusiveSetting() override;
  void InitExtraCommonVariable() override;
  QToolBar* InitControlTB() override;
  QStringList RenameCore(const QStringList& replaceeList) const override;
};

#endif  // RENAMEWIDGET_PREPENDPARENTFOLDERNAME_H
