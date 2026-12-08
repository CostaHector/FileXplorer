#include "AdvanceRenamer.h"
#include "FileBatchOps.h"
#include "RenamerKey.h"
#include "SizeTool.h"
#include "Configuration.h"
#include "PathTool.h"
#include "FileOsWalker.h"
#include "UndoRedo.h"
#include "PublicCheckMacro.h"
#include "StyleSheet.h"
#include "NotificatorMacro.h"
#include "RenameNamesUnique.h"
#include "CommandsPreview.h"
#include "FileOpActs.h"
#include "TextDiffLineByLine.h"

#include <QScrollBar>
#include <QPushButton>

constexpr char AdvanceRenamer::NAME_SEP;

int AdvanceRenamer::execCore(AdvanceRenamer* self) {
  CHECK_NULLPTR_RETURN_INT(self, -1);
  return self->exec();
}

AdvanceRenamer::AdvanceRenamer(QWidget* parent) //
  : QDialog{parent} {
  m_nameExtIndependent = new (std::nothrow) QCheckBox{tr("Name Ext Independent"), this};
  CHECK_NULLPTR_RETURN_VOID(m_nameExtIndependent)
  m_nameExtIndependent->setToolTip("Display the base name and extension in separate columns.\n"
                                   "Rename rules apply to base name column only.");

  m_recursiveCB = new (std::nothrow) QCheckBox{tr("Recursive"), this};
  CHECK_NULLPTR_RETURN_VOID(m_recursiveCB)
  m_recursiveCB->setToolTip("Recursive rename.\n"
                            "Rules will also work on itself and its subdirectories");

  regexValidLabel = new (std::nothrow) StateLabel{tr("Regex expression state"), this};
  CHECK_NULLPTR_RETURN_VOID(regexValidLabel)

  m_includeRelatedAct = new QAction{QIcon{":img/EXPAND_ALL"}, tr("Include Related"), this};
  m_includeRelatedAct->setCheckable(true);
  m_includeRelatedAct->setChecked(getConfig(RenamerKey::INCLUDING_RELATED_FILES).toBool());

  m_mainLayout = new (std::nothrow) QVBoxLayout{this};
  CHECK_NULLPTR_RETURN_VOID(m_mainLayout);

  setWindowFlags(Qt::Window | Qt::WindowSystemMenuHint | Qt::WindowMaximizeButtonHint | Qt::WindowCloseButtonHint);
}

AdvanceRenamer::~AdvanceRenamer() {
  saveDialogGeometry();
  setConfig(RenamerKey::INCLUDING_RELATED_FILES, IsIncludingRelatedFiles());
}

void AdvanceRenamer::showEvent(QShowEvent* event) {
  if (!m_geometryRestoredOnce) {
    ReadSettings();
  }
  StyleSheet::UpdateTitleBar(this);
  QDialog::showEvent(event);
}

void AdvanceRenamer::saveDialogGeometry() {
  QByteArray newDialogGeometry = saveGeometry();
  if (newDialogGeometry != m_dialogGeometry) {
    Configuration().setValue("Geometry/ADVANCE_RENAMER", newDialogGeometry);
  }
}

void AdvanceRenamer::ReadSettings() {
  m_geometryRestoredOnce = true;
  m_dialogGeometry = Configuration().value("Geometry/ADVANCE_RENAMER").toByteArray();
  if (m_dialogGeometry.isEmpty()) {
    setGeometry(SizeTool::DEFAULT_GEOMETRY);
  } else {
    restoreGeometry(m_dialogGeometry);
  }
}

void AdvanceRenamer::initCommonSetting() {
  m_recursiveCB->setChecked(getConfig(RenamerKey::INCLUDING_DIR).toBool());
  const bool bNameExtIndependent{getConfig(RenamerKey::NAME_EXT_INDEPENDENT).toBool()};
  m_nameExtIndependent->setChecked(bNameExtIndependent);
  m_oExtTE->setVisible(bNameExtIndependent);
  m_nExtTE->setVisible(bNameExtIndependent);
}

QHBoxLayout* AdvanceRenamer::GetNameEditsLayout() {
  m_relNameTE = new (std::nothrow) QPlainTextEdit{this};
  CHECK_NULLPTR_RETURN_NULLPTR(m_relNameTE)
  m_relNameTE->setProperty("UseCodeFontFamily", true);
  m_relNameTE->setTextInteractionFlags(Qt::TextSelectableByMouse | Qt::TextSelectableByKeyboard);
  m_relNameTE->setWordWrapMode(QTextOption::WrapMode::NoWrap);

  m_oBaseTE = new (std::nothrow) QPlainTextEdit{this};
  CHECK_NULLPTR_RETURN_NULLPTR(m_oBaseTE)
  m_oBaseTE->setProperty("UseCodeFontFamily", true);
  m_oBaseTE->setTextInteractionFlags(Qt::TextSelectableByMouse | Qt::TextSelectableByKeyboard);
  m_oBaseTE->setWordWrapMode(QTextOption::WrapMode::NoWrap);

  m_oExtTE = new (std::nothrow) QPlainTextEdit{this};
  CHECK_NULLPTR_RETURN_NULLPTR(m_oExtTE)
  m_oExtTE->setProperty("UseCodeFontFamily", true);
  m_oExtTE->setTextInteractionFlags(Qt::TextSelectableByMouse | Qt::TextSelectableByKeyboard);

  m_nBaseTE = new (std::nothrow) MultiCursorEditor{this};
  CHECK_NULLPTR_RETURN_NULLPTR(m_nBaseTE)
  m_nBaseTE->setProperty("UseCodeFontFamily", true);
  m_nBaseTE->setWordWrapMode(QTextOption::WrapMode::NoWrap);

  m_nExtTE = new (std::nothrow) QPlainTextEdit{this};
  CHECK_NULLPTR_RETURN_NULLPTR(m_nExtTE)
  m_nExtTE->setProperty("UseCodeFontFamily", true);
  m_nExtTE->setWordWrapMode(QTextOption::WrapMode::NoWrap);

  auto* nameEditLayout = new (std::nothrow) QHBoxLayout;
  CHECK_NULLPTR_RETURN_NULLPTR(nameEditLayout);
  nameEditLayout->addWidget(m_relNameTE);
  nameEditLayout->addWidget(m_oBaseTE);
  nameEditLayout->addWidget(m_oExtTE);
  nameEditLayout->addWidget(m_nBaseTE);
  nameEditLayout->addWidget(m_nExtTE);
  nameEditLayout->setStretch(0, 3);
  nameEditLayout->setStretch(1, 8);
  nameEditLayout->setStretch(2, 1);
  nameEditLayout->setStretch(3, 8);
  nameEditLayout->setStretch(4, 1);
  return nameEditLayout;
}

QDialogButtonBox* AdvanceRenamer::GetDlgButtonBox() {
  auto* buttonBox = new (std::nothrow) QDialogButtonBox{QDialogButtonBox::Ok | QDialogButtonBox::Cancel | QDialogButtonBox::Help, this};
  CHECK_NULLPTR_RETURN_NULLPTR(buttonBox)
  buttonBox->setOrientation(Qt::Orientation::Horizontal);

  if (QPushButton* pOkBtn = buttonBox->button(QDialogButtonBox::Ok)) {
    pOkBtn->setIcon(QIcon(":img/SAVED"));
    pOkBtn->setShortcut(QKeySequence(Qt::Key::Key_F10));
    pOkBtn->setToolTip(QString("<b>%1 (%2)</b><br/> Apply changes right now.") //
                           .arg(pOkBtn->text(), pOkBtn->shortcut().toString()));
    StyleSheet::UpdateApplyPushButton(pOkBtn);

    connect(pOkBtn, &QPushButton::clicked, this, &AdvanceRenamer::onApply);
  }

  connect(m_buttonBox, &QDialogButtonBox::rejected, this, &QDialog::close);

  if (QPushButton* pHelpBtn = buttonBox->button(QDialogButtonBox::Help)) {
    pHelpBtn->setText(tr("See commands..."));
    pHelpBtn->setCheckable(true);
    pHelpBtn->setChecked(false);
    connect(pHelpBtn, &QPushButton::toggled, this, &AdvanceRenamer::onHelpRequested);
  }

  if (QPushButton* pDiffBtn = buttonBox->addButton(tr("View Diff"), QDialogButtonBox::ButtonRole::ActionRole)) {
    pDiffBtn->setShortcut(QKeySequence(Qt::Key_F5));
    pDiffBtn->setToolTip(QString("<b>%1 (%2)</b><br/> View diff between old and new base names.") //
                             .arg(pDiffBtn->text(), pDiffBtn->shortcut().toString()));
    buttonBox->addButton(pDiffBtn, QDialogButtonBox::ActionRole);
    connect(pDiffBtn, &QPushButton::clicked, this, &AdvanceRenamer::onDiffApplyNow);
  }

  return buttonBox;
}

void AdvanceRenamer::init() {
  InitExtraCommonVariable();
  InitExtraMemberWidget();

  m_controlBar = InitControlTB();
  CHECK_NULLPTR_RETURN_VOID(m_controlBar)
  m_controlBar->addAction(m_includeRelatedAct);

  m_nameEditLayout = GetNameEditsLayout();
  CHECK_NULLPTR_RETURN_VOID(m_nameEditLayout)
  m_buttonBox = GetDlgButtonBox();
  CHECK_NULLPTR_RETURN_VOID(m_buttonBox)

  m_mainLayout->addWidget(m_controlBar);
  m_mainLayout->addLayout(m_nameEditLayout);
  m_mainLayout->addWidget(m_buttonBox);
  m_mainLayout->setSpacing(0);
  m_mainLayout->setContentsMargins(5, 5, 5, 5);

  /* don't move this section up (Don't set state before UI)*/
  initCommonSetting();    // 共用配置
  initExclusiveSetting(); // 独有配置
  /* don't move this section up */

  Subscribe();
  extraSubscribe();
}

void AdvanceRenamer::Subscribe() {
  connect(m_nameExtIndependent, &QCheckBox::stateChanged, this, &AdvanceRenamer::onNameExtRespective);
  connect(m_recursiveCB, &QCheckBox::stateChanged, this, &AdvanceRenamer::onIncludingSub);
  connect(m_includeRelatedAct, &QAction::toggled, this, &AdvanceRenamer::onIncludingRelatedFilesToggled);

  connect(m_nBaseTE->verticalScrollBar(), &QScrollBar::valueChanged, this, [this](const int position) {
    m_relNameTE->verticalScrollBar()->setValue(position);
    m_oBaseTE->verticalScrollBar()->setValue(position);
    m_oExtTE->verticalScrollBar()->setValue(position);
    m_nExtTE->verticalScrollBar()->setValue(position);
  });
}

void AdvanceRenamer::onHelpRequested(bool bShowCmd) {
  if (m_commandsPreview == nullptr) {
    m_commandsPreview = new (std::nothrow) CommandsPreview{"COMMANDS_PREVIEW", this};
    CHECK_NULLPTR_RETURN_VOID(m_commandsPreview);
    m_mainLayout->insertWidget(m_mainLayout->count() - 1, m_commandsPreview);
  }
  m_commandsPreview->setHidden(!bShowCmd);
  if (bShowCmd) {
    onApply(true);
  }
}

void AdvanceRenamer::onDiffApplyNow(bool bSkipIfLinesOverLimit) {
  // 初始化场景时： bSkipIfLinesOverLimit=true， 点击按钮场景时bSkipIfLinesOverLimit=false
  // only show diff in 128 lines
  constexpr int DIFF_APPLY_LINES_LIMIT = 128;
  if (bSkipIfLinesOverLimit && mNames.size() > DIFF_APPLY_LINES_LIMIT) {
    return;
  }
  if (m_diffApplier == nullptr) {
    m_diffApplier = new TextDiffLineByLine::DiffApplier{m_oBaseTE->document(), m_nBaseTE->document(), this};
  }
  m_diffApplier->onContentsChanged(mNames, m_nBaseTE->toPlainText().split(NAME_SEP));
}

bool AdvanceRenamer::onApply(const bool isOnlyHelp) {
  // 点击应用按钮时， isOnlyHelp=false， 点击帮助按钮时isOnlyHelp=true；
  const QStringList& relNameList = mRelToNameWithNoRoot;
  const QStringList& oldCompleteNameList = mNames;
  const QStringList& oldSuffixList = mExts;

  const QStringList newCompleteNameList = m_nBaseTE->toPlainText().split(NAME_SEP);
  const QStringList newSuffixList = m_nExtTE->toPlainText().split(NAME_SEP);

  RenameNamesUnique renameHelper{mWorkPath, relNameList, oldCompleteNameList, oldSuffixList, newCompleteNameList, newSuffixList, m_recursiveCB->isChecked()};
  renameHelper();
  if (!renameHelper) {
    const QString& rejectMsg = renameHelper.Details();
    LOG_ERR_NP("Cannot do rename commands", rejectMsg);
    return false;
  }
  // rename files first, than its folders;
  using namespace FileOperatorType;
  const BATCH_COMMAND_LIST_TYPE renameCmds(renameHelper.getRenameCommands());
  if (isOnlyHelp) {
    QString cmds;
    for (const ACMD& cmd : renameCmds) {
      cmds += cmd.toStr();
      cmds += '\n';
    }
    m_commandsPreview->setPlainText(cmds);
    return true;
  }
  emit FileOpActs::GetInst().unlockOccupiedFiles();

  const bool allSucceed{UndoRedo::GetInst().Do(renameCmds)};
  SetApplyResult(allSucceed);
  QDialog::accept();

  if (!allSucceed) {
    LOG_ERR_NP("Batch commands partially failed", "See details in log");
    return false;
  }
  LOG_OK_P("[Ok]Batch commands rename", "Commands count %d", renameCmds.size());
  return true;
}

void AdvanceRenamer::onRegex(const int regexState) {
  const bool isRegexEnabled{regexState == Qt::Checked};
  setConfig(RenamerKey::REGEX_ENABLED, isRegexEnabled);
  OnlyTriggerRenameCore();
}

void AdvanceRenamer::onIncludingSub(int includingSubState) {
  const bool isIncludingDir = includingSubState == Qt::Checked;
  setConfig(RenamerKey::INCLUDING_DIR, isIncludingDir);
  InitTextEditContent(mWorkPath, mSelectedNames);
}

void AdvanceRenamer::onNameExtRespective(int bStateIndependent) {
  const bool bNameExt{bStateIndependent == Qt::Checked};
  setConfig(RenamerKey::NAME_EXT_INDEPENDENT, bNameExt);
  m_oExtTE->setHidden(!bNameExt);
  m_nExtTE->setHidden(!bNameExt);
  if (bNameExt) {
    for (int i = 0; i < mExts.size(); ++i) {
      std::tie(mNames[i], mExts[i]) = PathTool::GetBaseNameExt(mNames[i]);
    }
  } else {
    for (int i = 0; i < mExts.size(); ++i) {
      mNames[i] += mExts[i];
      mExts[i].clear();
    }
  }
  UpdateNameAndExt();
}

void AdvanceRenamer::setNewBaseNames(const QStringList& newCompleteBaseNames) {
  m_nBaseTE->setPlainText(newCompleteBaseNames.join(NAME_SEP));
}

void AdvanceRenamer::setNewDotExts(const QStringList& dotExts) {
  m_nExtTE->setPlainText(dotExts.join(NAME_SEP));
}

void AdvanceRenamer::UpdateNameAndExt() {
  const QString suffixs = mExts.join(NAME_SEP);
  m_oBaseTE->setPlainText(mNames.join(NAME_SEP));
  m_oExtTE->setPlainText(suffixs);

  OnlyTriggerRenameCore();
}

void AdvanceRenamer::onIncludingRelatedFilesToggled(bool bInclude) {
  const QStringList needRenames{bInclude ? FileBatchOps::ExpandRelatedFiles(mWorkPath, mSelectedNames) : mSelectedNames};

  const bool bSubDir{m_recursiveCB->isChecked()};
  const bool bSuffixInsideFilename{!m_nameExtIndependent->isChecked()};

  FileOsWalker osWalker{mWorkPath, bSuffixInsideFilename};
  osWalker(needRenames, bSubDir);
  FilterNames(osWalker);
  mRelToNameWithNoRoot.swap(osWalker.relToNames);
  mNames.swap(osWalker.completeNames);
  mExts.swap(osWalker.suffixs);
  mSelectedFilesFullPath.swap(osWalker.filesFullPath);
  m_relNameTE->setPlainText(mRelToNameWithNoRoot.join(NAME_SEP));
  if (!m_hasInitDefaultConfigAfterItemsSpecified) {
    InitDefaultConfigAfterItemsSpecified();
    m_hasInitDefaultConfigAfterItemsSpecified = true;
  }

  UpdateNameAndExt();
  setWindowTitle(windowTitleFormat.arg(mNames.size()).arg(mWorkPath));
}

void AdvanceRenamer::InitTextEditContent(const QString& workPath, const QStringList& selectedNames) {
  mWorkPath = workPath;           // will never change
  mSelectedNames = selectedNames; // will never change
  onIncludingRelatedFilesToggled(IsIncludingRelatedFiles());
}

void AdvanceRenamer::OnlyTriggerRenameCore() {
  // will not call OSWalker; only update complete name;
  const QStringList newCompleteBaseNames = RenameCore(mNames);
  setNewBaseNames(newCompleteBaseNames);
  const QStringList& newSuffixs = RenameCoreSuffix(mExts);
  setNewDotExts(newSuffixs);

  onDiffApplyNow(true);

  setWindowTitle(windowTitleFormat.arg(mNames.size()).arg(mWorkPath));
}

QStringList AdvanceRenamer::MultiLineStr2StrList(const KV& kv) {
  if (kv.dataType() != GeneralDataType::Type::MULTI_LINE_STR) {
    LOG_W("Key[%s] type[%d] not support", kv.name, kv.dataType());
    return {};
  }
  const QString multiLineSeperatedByNewLine = Configuration().value(kv.name, kv.v.data.str).toString();
  const QStringList strList{multiLineSeperatedByNewLine.split(NAME_SEP, Qt::KeepEmptyParts)};
  return strList;
}
