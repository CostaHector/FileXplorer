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
  static int execCore(AdvanceRenamer* self);
  explicit AdvanceRenamer(QWidget* parent = nullptr);
  ~AdvanceRenamer();

  void ReadSettings();

  void initCommonSetting();
  virtual void initExclusiveSetting() {}
  QHBoxLayout* GetNameEditsLayout();
  QDialogButtonBox* GetDlgButtonBox();
  void init();

  void Subscribe();
  bool GetApplyResult() const { return m_bApplyResult; }
  bool onApply(const bool isOnlyHelp = false);
  void onRegex(const int regexState);
  void onIncludingSub(int includingSubState);
  void onNameExtRespective(int bStateIndependent);

  virtual bool isCaseChangedOnly() const { return false; }
  virtual void FilterNames(FileOsWalker& /*walker*/) const {}
  void UpdateNameAndExt();
  void InitTextEditContent(const QString& workPath, const QStringList& selectedNames);
  void OnlyTriggerRenameCore();
  void setNewBaseNames(const QStringList& newBaseNames);
  void setNewDotExts(const QStringList& dotExts);
  QStringList GetSelectedFilesFullPath() const { return mSelectedFilesFullPath; }
  virtual void InitExtraCommonVariable() {}
  virtual void InitExtraMemberWidget() {}
  virtual QToolBar* InitControlTB() = 0;
  virtual void extraSubscribe() {}
  virtual QStringList RenameCore(const QStringList& replaceeList) const = 0;
  virtual const QStringList& RenameCoreSuffix(const QStringList& replaceeList) const { return replaceeList; }

  QString windowTitleFormat = "%1 | %2";

 protected:
  static constexpr char NAME_SEP = '\n';
  void showEvent(QShowEvent* event) override;
  virtual void InitDefaultConfigAfterItemsSpecified() {}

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

  QCheckBox* m_nameExtIndependent{nullptr};
  QCheckBox* m_recursiveCB{nullptr};
  StateLabel* regexValidLabel{nullptr};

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
  void onHelpRequested(bool bShowCmd);
  void onDiffApplyNow(bool bSkipIfLinesOverLimit);
  void SetApplyResult(bool applyResult) { m_bApplyResult = applyResult; }
  bool IsIncludingRelatedFiles() const {return m_includeRelatedAct != nullptr && m_includeRelatedAct->isChecked(); }
  void onIncludingRelatedFilesToggled(bool bInclude);
  bool m_hasInitDefaultConfigAfterItemsSpecified{false};

  QTextBrowser* m_commandsPreview{nullptr};
  QDialogButtonBox* m_buttonBox{nullptr};

  QAction* m_includeRelatedAct{nullptr};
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
