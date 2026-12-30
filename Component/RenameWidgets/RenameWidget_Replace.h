#ifndef RENAMEWIDGET_REPLACE_H
#define RENAMEWIDGET_REPLACE_H
#include "AdvanceRenamer.h"
#include <QComboBox>

class RenameWidget_Replace : public AdvanceRenamer {
  Q_OBJECT
 public:
  using AdvanceRenamer::AdvanceRenamer;

 protected:
  void InitExtraCommonVariable() override;
  void initExclusiveSetting() override;
  QComboBox* m_newStrCB{nullptr};
  DefaultSwitchSetting m_newStrDefault;

 private:
  QToolBar* InitControlTB() override;
  void extraSubscribe() override;
  void InitExtraMemberWidget() override;
  QStringList RenameCore(const QStringList& replaceeList) const override;

  void onRegex(const int regexState);
  void onOldStrDefaultModeChanged(int oldStrDefaultMode);
  void onCaseSensitiveModeChanged(int caseSensitiveState);
  bool UpdateOldStrCbCurrentText();
  void InitDefaultConfigAfterItemsSpecified() override;

  QComboBox* m_oldStrCB{nullptr};
  QComboBox* m_strReplaceRangeModeCB{nullptr};
  QCheckBox* m_caseSensitive{nullptr};
  QCheckBox* m_regexCB{nullptr};
};

class RenameWidget_Delete : public RenameWidget_Replace {
 public:
  using RenameWidget_Replace::RenameWidget_Replace;

 private:
  void initDefaultSwitchSetting() override;
  void initExclusiveSetting() override;
  void InitExtraCommonVariable() override;
};

#endif  // RENAMEWIDGET_REPLACE_H
