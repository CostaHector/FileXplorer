#include <QtTest/QtTest>
#include "CastAliasManager.h"
#include "PlainTestSuite.h"

#include "BeginToExposePrivateMember.h"
#include "RenameWidget_SecondaryName2PrimaryName.h"
#include "EndToExposePrivateMember.h"
#include "Configuration.h"
#include "RenamerKey.h"
#include "RenameHelper.h"

#include <mockcpp/mokc.h>
#include <mockcpp/GlobalMockObject.h>
#include <mockcpp/MockObject.h>
#include <mockcpp/MockObjectHelper.h>
USING_MOCKCPP_NS

    class RenameWidget_SecondaryName2PrimaryNameTest : public PlainTestSuite {
  Q_OBJECT
public:
private slots:
  void init() {  //
    Configuration().clear();
    GlobalMockObject::reset();
  }

  void cleanup() { GlobalMockObject::verify(); }

  void default_ok() {
    const QString currentPath{"/home/random_path"};
    const QStringList relNames
        {
        "captain america.json",
        "steve.json",
        };
    const QStringList replaceeList{
        "captain america",
        "steve",
    };
    const QStringList newNamesList{
        "Captain America",
        "Captain America",
    };
    CastAliasManager::getInst().clear();
    const CastAliasManager& castAliasMgr = CastAliasManager::getInst();
    QCOMPARE(castAliasMgr.count(), 0);

    int minWordsInAName{0}, maxWordsInAName{0};
    MOCKER(RenameHelper::ReplaceSecondaryNameByPrimaryName)
        .expects(exactly(2))
        .with(eq(replaceeList), spy(minWordsInAName), spy(maxWordsInAName), eq(castAliasMgr.data()))
        .will(returnValue(newNamesList));

    RenameWidget_SecondaryName2PrimaryName ce;
    ce.init();
    ce.InitTextEditContent(currentPath, relNames);

    QVERIFY(ce.m_reloadActorAliasRulesNow != nullptr);
    QVERIFY(ce.m_minWordsSB != nullptr);
    QVERIFY(ce.m_maxWordsSB != nullptr);
    // 分离 baseName 和 extName
    QVERIFY(ce.m_nameSeparateExtCB != nullptr);
    QCOMPARE(ce.m_nameSeparateExtCB->isChecked(), true);
    QCOMPARE(ce.m_nameSeparateExtCB->isEnabled(), false);

    QCOMPARE(RenamerKey::MIN_WORDS_COUNT_IN_A_NAME.v.data.i, 1);
    QCOMPARE(ce.m_minWordsSB->value(), 1);
    QCOMPARE(minWordsInAName, 1);
    QCOMPARE(RenamerKey::MAX_WORDS_COUNT_IN_A_NAME.v.data.i, 3);
    QCOMPARE(ce.m_maxWordsSB->value(), 3);
    QCOMPARE(maxWordsInAName, 3);

    QCOMPARE(ce.m_nBaseTE->toPlainText(), "Captain America\nCaptain America");
    QCOMPARE(ce.m_nExtTE->toPlainText(), ".json\n.json");

    ce.m_maxWordsSB->setValue(2);
    QCOMPARE(ce.m_maxWordsSB->value(), 2);
    QCOMPARE(maxWordsInAName, 2);
  }
};

#include "RenameWidget_SecondaryName2PrimaryNameTest.moc"
REGISTER_TEST(RenameWidget_SecondaryName2PrimaryNameTest, false)