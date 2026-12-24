#include <QtTest/QtTest>
#include "FileTool.h"
#include "PlainTestSuite.h"

#include "BeginToExposePrivateMember.h"
#include "CastAliasManager.h"
#include "EndToExposePrivateMember.h"

#include <mockcpp/mokc.h>
#include <mockcpp/GlobalMockObject.h>
#include <mockcpp/MockObject.h>
#include <mockcpp/MockObjectHelper.h>
USING_MOCKCPP_NS

    class CastAliasManagerTest : public PlainTestSuite {
  Q_OBJECT
public:
private slots:
  void init() { //
    CastAliasManager::getInst().clear();
    GlobalMockObject::reset();
  }

  void cleanup() {
    GlobalMockObject::verify();
  }

  void InitializeImpl_ok() {
    CastAliasManager& castAkaInst = CastAliasManager::getInst();
    castAkaInst.clear();

    castAkaInst.InitializeImpl("inexist/cast_aka_list.txt");  //
    QVERIFY(castAkaInst.CastAkaMap().isEmpty());

    // "Captain America,Steve\nCristiano Ronaldo,CR7"
    MOCKER(FileTool::StringTextReader)
        .expects(exactly(3))
        .with(eq(QString{"exist/cast_aka_list.txt"}), eq((bool*)nullptr)) // eq((bool*)nullptr)
        .will(returnValue(QString{"Captain America,Steve\nCristiano Ronaldo,CR7\n"}))
        .then(returnValue(QString{"Captain America,Steve\nCristiano Ronaldo,CR7\nRicardo Santos Leite,Kaka\n"}))
        .then(returnValue(QString{"Captain America,Steve\nCristiano Ronaldo,CR7\nRicardo Santos Leite,Kaka\n"}));

    castAkaInst.InitializeImpl("exist/cast_aka_list.txt");
    const TCastAliasData expectAkaMap1{
                                       {"steve", "Captain America"},
                                       {"captain america", "Captain America"},
                                       {"cr7", "Cristiano Ronaldo"},
                                       {"cristiano ronaldo", "Cristiano Ronaldo"},
                                       };
    QCOMPARE(castAkaInst.CastAkaMap(), expectAkaMap1);

    QCOMPARE(castAkaInst.ForceReloadImpl(), std::make_pair(2, 0)); // 增量2
    const TCastAliasData expectAkaMap2{
                                       {"steve", "Captain America"},
                                       {"captain america", "Captain America"},
                                       {"cr7", "Cristiano Ronaldo"},
                                       {"cristiano ronaldo", "Cristiano Ronaldo"},
                                       {"kaka", "Ricardo Santos Leite"},
                                       {"ricardo santos leite", "Ricardo Santos Leite"},
                                       };
    QCOMPARE(castAkaInst.CastAkaMap(), expectAkaMap2);

    QCOMPARE(castAkaInst.ForceReloadImpl(), std::make_pair(0, 0)); // 增量0
  }
};

#include "CastAliasManagerTest.moc"
REGISTER_TEST(CastAliasManagerTest, false)
