#ifndef RENAMEWIDGET_DIGIT2ALPHA_H
#define RENAMEWIDGET_DIGIT2ALPHA_H

#include "AdvanceRenamer.h"

class RenameWidget_Digit2Alpha : public AdvanceRenamer {
public:
  using AdvanceRenamer::AdvanceRenamer;

private:
  void InitExtraCommonVariable() override;
  QToolBar* InitControlTB() override;
  QStringList RenameCore(const QStringList& replaceeList) const override;
};

#endif // RENAMEWIDGET_DIGIT2ALPHA_H
