#ifndef ADVANCERENAMER_H
#define ADVANCERENAMER_H

#include <QCheckBox>
#include <QDialog>
#include <QDialogButtonBox>
#include <QHBoxLayout>
#include <QVBoxLayout>
#include <QPlainTextEdit>
#include <QTextBrowser>
#include <QToolBar>
#include "StateLabel.h"
#include "MultiCursorEditor.h"

class FileOsWalker;
struct KV;
namespace TextDiffLineByLine {
class DiffApplier;
}

class AdvanceRenamer : public QDialog {
  Q_OBJECT
public:
  struct DefaultSwitchSetting {
    DefaultSwitchSetting() = default;
    explicit DefaultSwitchSetting(bool _bValid, bool _bChecked, bool _bEnabled, bool _bHidden) :
      bValid{_bValid}, bChecked{_bChecked}, bEnabled{_bEnabled}, bHidden{_bHidden} {
    }
    bool isCfgFileWork() const { return !bValid; }
    bool isChecked(bool checkedFromCfgFile) const { return bValid ? bChecked : checkedFromCfgFile; };
    bool isComponentEnabled() const { return !bValid || bEnabled; }
    bool isHidden() const { return bValid && bHidden; };
  private:
    bool bValid {false};
    bool bChecked {false};
    bool bEnabled {true};
    bool bHidden {false};
  };

  static int execCore(AdvanceRenamer* self);
  explicit AdvanceRenamer(QWidget* parent = nullptr);
  ~AdvanceRenamer();

  void init();

  bool GetApplyResult() const { return m_bApplyResult; }
  bool IsIncludingRelatedFiles() const {return m_includeRelatedCB != nullptr && m_includeRelatedCB->isChecked(); }

  virtual bool isCaseChangedOnly() const { return false; }

  void InitTextEditContent(const QString& workPath, const QStringList& selectedNames);
  void OnlyTriggerRenameCore();
  void setNewBaseNames(const QStringList& newBaseNames);
  void setNewDotExts(const QStringList& dotExts);
  QStringList GetSelectedFilesFullPath() const { return mSelectedFilesFullPath; }

  QString windowTitleFormat = "%1 | %2";

protected:
  virtual void initDefaultSwitchSetting() {}
  virtual void InitExtraCommonVariable() {}
  virtual void InitExtraMemberWidget() {}
  virtual QToolBar* InitControlTB() = 0;
  virtual void initExclusiveSetting() {}
  virtual void extraSubscribe() {}
  virtual QStringList RenameCore(const QStringList& replaceeList) const = 0;
  virtual const QStringList& RenameCoreSuffix(const QStringList& replaceeList) const { return replaceeList; }
  virtual void InitDefaultConfigAfterItemsSpecified() {}
  virtual void FilterNames(FileOsWalker& /*walker*/) const {}

  static constexpr char NAME_SEP = '\n';

  void showEvent(QShowEvent* event) override;

  QString preAt(int i) const {
    if (i < 0 || i >= mNames.size()) return "";
    return mRelToNameWithNoRoot[i];
  }
  QString fileNameAt(int i) const {
    if (i < 0 || i >= mNames.size()) return "";
    return mNames[i] + mExts[i];
  }
  QString relativePathAt(int i) const {
    if (i < 0 || i >= mNames.size()) return "";
    return mRelToNameWithNoRoot[i] + fileNameAt(i);
  }
  int pathBeforeItemCharsCountAt(int i) const {
    if (i < 0 || i >= mNames.size()) return 0;
    return mWorkPath.size() + mRelToNameWithNoRoot[i].size();
  }

  QCheckBox* m_nameSeparateExtCB{nullptr};
  DefaultSwitchSetting m_nameSeparateExtDefault;
  QCheckBox* m_recursiveCB{nullptr};
  DefaultSwitchSetting m_recursiveDefault;
  QCheckBox* m_includeRelatedCB{nullptr};
  DefaultSwitchSetting m_includeRelatedDefault;
  StateLabel* m_statusLabel{nullptr};
  DefaultSwitchSetting m_statusDefault;

  QString mWorkPath;
  QStringList mSelectedNames;
  QStringList mRelToNameWithNoRoot;  // (no root) relative path to file. e.g. "/" or "/pre/"
  QStringList mSelectedFilesFullPath;

  QStringList mNames;  // with extension or without
  QStringList mExts;   // dot and extension

  QPlainTextEdit* m_relNameTE{nullptr};

  QPlainTextEdit* m_oBaseTE{nullptr};
  QPlainTextEdit* m_oExtTE{nullptr};
  // absolutefilepath = m_pre + m_relNameTE + m_oBaseTE + m_oExtTE
  MultiCursorEditor* m_nBaseTE{nullptr};
  QPlainTextEdit* m_nExtTE{nullptr};

  static QStringList MultiLineStr2StrList(const KV& kv);

private:
  void ReadSettings();
  void initCommonSetting();
  QHBoxLayout* GetNameEditsLayout();
  QDialogButtonBox* GetDlgButtonBox();
  void Subscribe();
  void UpdateNameAndExt();

  bool onApply(const bool isOnlyHelp = false);
  void onIncludingSub(bool isIncludingDir);
  void onNameExtRespective(bool bNameExtSeperate);
  void onIncludingRelatedFilesToggled(bool bIncludeSub);

  void onHelpRequested();
  void onDiffApplyNow(bool bSkipIfLinesOverLimit);
  void SetApplyResult(bool applyResult) { m_bApplyResult = applyResult; }

  void initItemsListNeedRename(bool bIncludeSub);

  bool m_hasInitDefaultConfigAfterItemsSpecified{false};

  QTextBrowser* m_commandsPreview{nullptr};
  QDialogButtonBox* m_buttonBox{nullptr};

  QToolBar* m_controlBar{nullptr};
  QHBoxLayout* m_nameEditLayout{nullptr};
  QVBoxLayout* m_mainLayout{nullptr};
  bool m_bApplyResult{false};

  TextDiffLineByLine::DiffApplier *m_diffApplier{nullptr};

  void saveDialogGeometry();
  QByteArray m_dialogGeometry;
  bool m_geometryRestoredOnce{false};
};

#endif  // ADVANCERENAMER_H
