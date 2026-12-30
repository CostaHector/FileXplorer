#include <QtTest/QtTest>
#include "PlainTestSuite.h"

#include "BeginToExposePrivateMember.h"
#include "RenameWidget_Replace.h"
#include "EndToExposePrivateMember.h"

#include "Configuration.h"
#include "TDir.h"

class RenameWidget_ReplaceTest : public PlainTestSuite {
  Q_OBJECT
 public:
  TDir mTDir;
 private slots:
  void initTestCase() {
    QVERIFY(mTDir.IsValid());
    const QList<FsNodeEntry> nodesEntries  //
        {
            {"Common Prefixsuper/Common PrefixChris Evans.jpg", false, ""},
            {"Common Prefixsuper/Common PrefixChris Evans.pson", false, ""},
            {"Common PrefixHenry Cavill.jpg", false, ""},
        };
    QCOMPARE(mTDir.createEntries(nodesEntries), nodesEntries.size());
  }
  void init() {
    Configuration().clear();
  }

  void replace_ok() {
    const QString replacePath{mTDir.path()};
    const QStringList selectFileNames{"Common Prefixsuper",  // selection sequence decide rowSelections()
                                      "Common PrefixHenry Cavill.jpg"};

    RenameWidget_Replace pReplace;
    // file | .txt, including sub
    pReplace.m_nameSeparateExtDefault = AdvanceRenamer::DefaultSwitchSetting{true, true, true, false};
    pReplace.m_recursiveDefault = AdvanceRenamer::DefaultSwitchSetting{true, true, true, false};

    pReplace.init();
    pReplace.setModal(true);
    QCOMPARE(pReplace.m_regexCB->isChecked(), false);

    // 指定路径后初始配置正确
    QCOMPARE(pReplace.m_strReplaceRangeModeCB->currentText(), "longest common prefix");
    QCOMPARE(pReplace.m_oldStrCB->currentText(), "");
    QCOMPARE(pReplace.m_newStrCB->currentText(), "");
    pReplace.InitTextEditContent(replacePath, selectFileNames);
    QCOMPARE(pReplace.m_oldStrCB->currentText(), "Common Prefix");
    QCOMPARE(pReplace.m_newStrCB->currentText(), "Common Prefix");


    QCOMPARE(pReplace.mSelectedNames, (QStringList{"Common Prefixsuper", "Common PrefixHenry Cavill.jpg"}));
    QCOMPARE(pReplace.mRelToNameWithNoRoot, (QStringList{"/", "/Common Prefixsuper/", "/Common Prefixsuper/", "/"}));
    QCOMPARE(pReplace.mNames, (QStringList{"Common Prefixsuper", "Common PrefixChris Evans", "Common PrefixChris Evans", "Common PrefixHenry Cavill"}));
    QCOMPARE(pReplace.mExts, (QStringList{"", ".jpg", ".pson", ".jpg"}));

    const QString sPathLeftNoRoot = pReplace.m_relNameTE->toPlainText();
    const QString sOldName = pReplace.m_oBaseTE->toPlainText();
    const QString sOldExt = pReplace.m_oExtTE->toPlainText();
    QCOMPARE(sPathLeftNoRoot, "/\n/Common Prefixsuper/\n/Common Prefixsuper/\n/");
    QCOMPARE(sOldName, "Common Prefixsuper\nCommon PrefixChris Evans\nCommon PrefixChris Evans\nCommon PrefixHenry Cavill");
    QCOMPARE(sOldExt, "\n.jpg\n.pson\n.jpg");

    {
      const QString sNewName = pReplace.m_nBaseTE->toPlainText();
      const QString sNewExt = pReplace.m_nExtTE->toPlainText();
      QCOMPARE(sNewName, "Common Prefixsuper\nCommon PrefixChris Evans\nCommon PrefixChris Evans\nCommon PrefixHenry Cavill");
      QCOMPARE(sNewExt, "\n.jpg\n.pson\n.jpg");
    }

    {  // when new name changed, Common Prefix->Captain Steve
      pReplace.m_newStrCB->setCurrentText("Captain Steve");
      const QString sNewName = pReplace.m_nBaseTE->toPlainText();
      const QString sNewExt = pReplace.m_nExtTE->toPlainText();
      QCOMPARE(sNewName, "Captain Stevesuper\nCaptain SteveChris Evans\nCaptain SteveChris Evans\nCaptain SteveHenry Cavill");
      QCOMPARE(sNewExt, "\n.jpg\n.pson\n.jpg");
    }

    {  // when old name changed, Henry Cavill->Captain Steve
      pReplace.m_oldStrCB->setCurrentText("Henry Cavill");
      const QString sNewName = pReplace.m_nBaseTE->toPlainText();
      const QString sNewExt = pReplace.m_nExtTE->toPlainText();
      QCOMPARE(sNewName, "Common Prefixsuper\nCommon PrefixChris Evans\nCommon PrefixChris Evans\nCommon PrefixCaptain Steve");
      QCOMPARE(sNewExt, "\n.jpg\n.pson\n.jpg");
    }

    {  // regex enabled, (Henry Cavill)|(Chris Evans)->Captain Steve
      pReplace.m_regexCB->setChecked(true);
      pReplace.m_oldStrCB->setCurrentText("(Henry Cavill)|(Chris Evans)");
      const QString sNewName = pReplace.m_nBaseTE->toPlainText();
      const QString sNewExt = pReplace.m_nExtTE->toPlainText();
      QCOMPARE(sNewName, "Common Prefixsuper\nCommon PrefixCaptain Steve\nCommon PrefixCaptain Steve\nCommon PrefixCaptain Steve");
      QCOMPARE(sNewExt, "\n.jpg\n.pson\n.jpg");
      QCOMPARE(pReplace.m_statusLabel->state(), StateLabel::LABEL_STATUS_E::SAVED);
    }

    {                                             // regex enabled but regex pattern invalid
      pReplace.m_oldStrCB->setCurrentText("([");  // invalid regex
      const QString sNewName = pReplace.m_nBaseTE->toPlainText();
      const QString sNewExt = pReplace.m_nExtTE->toPlainText();
      QCOMPARE(sNewName, "");
      QCOMPARE(sNewExt, "\n.jpg\n.pson\n.jpg");
      QCOMPARE(pReplace.m_statusLabel->state(), StateLabel::LABEL_STATUS_E::SAVED_NOT);
    }
  }

  void delete_ok() {
    const QString deletePath{mTDir.path()};
    const QStringList selectFileNames{"Common Prefixsuper",  // selection sequence decide rowSelections()
                                      "Common PrefixHenry Cavill.jpg"};

    RenameWidget_Delete pDelete;    
    pDelete.m_nameSeparateExtDefault = AdvanceRenamer::DefaultSwitchSetting{true, true, true, false};
    pDelete.m_recursiveDefault = AdvanceRenamer::DefaultSwitchSetting{true, true, true, false};

    pDelete.init();
    pDelete.setModal(true);
    QCOMPARE(pDelete.m_regexCB->isChecked(), false);
    QCOMPARE(pDelete.m_newStrCB->isEnabled(), false); // disabled this
    QCOMPARE(pDelete.m_newStrCB->isHidden(), true);

    QCOMPARE(pDelete.m_strReplaceRangeModeCB->currentText(), "longest common prefix");
    QCOMPARE(pDelete.m_oldStrCB->currentText(), "");
    QCOMPARE(pDelete.m_newStrCB->currentText(), "");
    pDelete.InitTextEditContent(deletePath, selectFileNames);
    QCOMPARE(pDelete.m_oldStrCB->currentText(), "Common Prefix");
    QCOMPARE(pDelete.m_newStrCB->currentText(), ""); // m_newStrCB should always be empty

    QCOMPARE(pDelete.mSelectedNames, (QStringList{"Common Prefixsuper", "Common PrefixHenry Cavill.jpg"}));
    QCOMPARE(pDelete.mRelToNameWithNoRoot, (QStringList{"/", "/Common Prefixsuper/", "/Common Prefixsuper/", "/"}));
    QCOMPARE(pDelete.mNames, (QStringList{"Common Prefixsuper", "Common PrefixChris Evans", "Common PrefixChris Evans", "Common PrefixHenry Cavill"}));
    QCOMPARE(pDelete.mExts, (QStringList{"", ".jpg", ".pson", ".jpg"}));
    const QString sPathLeftNoRoot = pDelete.m_relNameTE->toPlainText();
    const QString sOldName = pDelete.m_oBaseTE->toPlainText();
    const QString sOldExt = pDelete.m_oExtTE->toPlainText();
    QCOMPARE(sPathLeftNoRoot, "/\n/Common Prefixsuper/\n/Common Prefixsuper/\n/");
    QCOMPARE(sOldName, "Common Prefixsuper\nCommon PrefixChris Evans\nCommon PrefixChris Evans\nCommon PrefixHenry Cavill");
    QCOMPARE(sOldExt, "\n.jpg\n.pson\n.jpg");


    {  // new name is empty by default, "Common Prefix"->""
      const QString sNewName = pDelete.m_nBaseTE->toPlainText();
      const QString sNewExt = pDelete.m_nExtTE->toPlainText();
      QCOMPARE(sNewName, "super\nChris Evans\nChris Evans\nHenry Cavill");
      QCOMPARE(sNewExt, "\n.jpg\n.pson\n.jpg");
    }

    {  // ".*" -> ""
      pDelete.m_regexCB->setChecked(true);
      pDelete.m_oldStrCB->setCurrentText(".*");
      const QString sNewName = pDelete.m_nBaseTE->toPlainText();
      const QString sNewExt = pDelete.m_nExtTE->toPlainText();
      QCOMPARE(sNewName, "\n\n\n");
      QCOMPARE(sNewExt, "\n.jpg\n.pson\n.jpg");
      QCOMPARE(pDelete.m_statusLabel->state(), StateLabel::LABEL_STATUS_E::SAVED);
    }
  }
};

#include "RenameWidget_ReplaceTest.moc"
REGISTER_TEST(RenameWidget_ReplaceTest, false)
