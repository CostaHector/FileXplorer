#ifndef RENAMEWIDGET_REPLACE_H
#define RENAMEWIDGET_REPLACE_H
#include "AdvanceRenamer.h"
#include <QComboBox>

class RenameWidget_Replace : public AdvanceRenamer {
  Q_OBJECT
 public:
  using AdvanceRenamer::AdvanceRenamer;

  void InitExtraCommonVariable() override;
  QToolBar* InitControlTB() override;
  void extraSubscribe() override;
  void InitExtraMemberWidget() override;
  void initExclusiveSetting() override;

  QStringList RenameCore(const QStringList& replaceeList) const override;
  QString GetNewName() const { return m_newStrCB->currentText(); }

 protected:
  QComboBox* m_newStrCB{nullptr};

 private:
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
  explicit RenameWidget_Delete(QWidget* parent = nullptr);
  void initExclusiveSetting() override;
  void InitExtraCommonVariable() override;
};

#endif  // RENAMEWIDGET_REPLACE_H
