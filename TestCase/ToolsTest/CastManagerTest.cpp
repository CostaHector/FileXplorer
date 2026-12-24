#include <QtTest/QtTest>
#include "FileTool.h"
#include "PlainTestSuite.h"
// add necessary includes here

#include "BeginToExposePrivateMember.h"
#include "CastManager.h"
#include "EndToExposePrivateMember.h"

#include <mockcpp/mokc.h>
#include <mockcpp/GlobalMockObject.h>
#include <mockcpp/MockObject.h>
#include <mockcpp/MockObjectHelper.h>
USING_MOCKCPP_NS

    class CastManagerTest : public PlainTestSuite {
  Q_OBJECT
public:
  CastManager& actorMgr = CastManager::getInst();

private slots:
  void init() {
    GlobalMockObject::reset();
    actorMgr.clear();
  }
  void cleanup() {
    GlobalMockObject::verify();
  }

  void ForceReloadImpl_ok() {
    actorMgr.InitializeImpl("inexist/actor_list_file.txt", "");
    QCOMPARE(actorMgr.CastSet().size(), 0);

    // procedure
    const QString contentLF {
        "matt dallas\n"             // 双词
        "jensen ackles\n"           // 双词
        "@captain\n"                // 单词特殊字符@_0123456789
        "alex\n"                    // 单词
        "steve0123456789\n"         // 单词长词
    };
    const QString contentLF2 {
        "matt dallas\n"             // 双词
        "jensen ackles\n"           // 双词
        "@captain\n"                // 单词特殊字符@_0123456789
        "_wolverine\n"              // 单词特殊字符@_0123456789
        "alex\n"                    // 单词
        "steve0123456789\n"         // 单词长词
    };

    MOCKER(FileTool::StringTextReader)
        .expects(exactly(2))
        .with(eq(QString{"exist/actor_list_file.txt"}), eq((bool*)nullptr))
        .will(returnValue(contentLF))
        .then(returnValue(contentLF2));
    actorMgr.InitializeImpl("exist/actor_list_file.txt", "");
    QCOMPARE(actorMgr.CastSet().size(), 5);

    QString sentence{
        "alex Matt Dallas, Jensen Ackles, @Captain. steve0123456789"
    };

    QCOMPARE(actorMgr(sentence, false, -1), (QStringList{"@Captain", "Jensen Ackles", "Matt Dallas", "steve0123456789"}));
    QCOMPARE(actorMgr(sentence, true, -1), (QStringList{"@Captain", "Jensen Ackles", "Matt Dallas", "alex", "steve0123456789"}));

    QCOMPARE(actorMgr.ForceReloadImpl(), std::make_pair(1, 0));
    QCOMPARE(actorMgr.CastSet().size(), 6);
  }

  void operator_braces_override_ok() {
    // in FilterPerformersOut: 4 word not support now, only: 3 word, 2 word, 1 word support
    MOCKER(FileTool::StringTextReader)
        .expects(exactly(1))
        .with(eq(QString{"exist/actor_list_file.txt"}), eq((bool*)nullptr))
        .will(returnValue(QString{"jean le rond d'alembert\n"
                                  "frenkie de jong\n"
                                  "l hospital\n"
                                  "james\n"}));
    actorMgr.InitializeImpl("exist/actor_list_file.txt", "");
    QCOMPARE(actorMgr.CastSet().size(), 4);

    QCOMPARE(actorMgr.SplitSentence(""), (QStringList{}));        // empty string in empty list out
    QCOMPARE(actorMgr("", false), (QStringList{}));  // empty string in empty list out
    QCOMPARE(actorMgr("    ", false), (QStringList{}));

    // single quote not used to split
    // and/And(insensitive) used to split
    // continous /\ used to split
    const QString sentence{"Jean le Rond d'Alembert AND Frenkie de Jong///L Hospital\\\\James"};
    const QStringList& expectWordSection{"Jean", "le", "Rond", "d'Alembert", "Frenkie", "de", "Jong", "L", "Hospital", "James"};
    const QStringList& actualWordsList = actorMgr.SplitSentence(sentence);
    QCOMPARE(actualWordsList, expectWordSection);

    const QStringList& actualCast2 = actorMgr(sentence);
    QCOMPARE(actualCast2, (QStringList{"Frenkie de Jong", "L Hospital"}));
  }

  void ActorIncrement_WriteIntoLocalDictionaryFiles_ok() {
    actorMgr.InitializeImpl("exist/actor_list_file.txt", "");

    TCastInfoData inc1{"frenkie de jong", "l hospital"};
    TCastInfoData inc2{"frenkie de jong", "jensen ackles"};
    TCastInfoData allInc;
    allInc += inc1;
    allInc += inc2;

    QCOMPARE(actorMgr.ActorIncrement(inc1), inc1);
    QCOMPARE(actorMgr.CastSet().size(), 2);
    QCOMPARE(actorMgr.ActorIncrement(inc2), (TCastInfoData{"jensen ackles", }));
    QCOMPARE(actorMgr.CastSet().size(), 3);

    QString buffer;
    const QIODevice::OpenMode mode{QIODevice::OpenModeFlag::WriteOnly | QIODevice::OpenModeFlag::Append};
    MOCKER(FileTool::StringTextWriter)
        .expects(exactly(1))
        .with(eq(actorMgr.mLocalFilePath), spy(buffer), eq(mode))
        .will(returnValue(true));

    QCOMPARE(actorMgr.WriteIntoLocalDictionaryFiles(allInc), allInc.size());

    QVERIFY(buffer.contains("frenkie de jong\n"));
    QVERIFY(buffer.contains("l hospital\n"));
    QVERIFY(buffer.contains("jensen ackles\n"));
  }
};

#include "CastManagerTest.moc"
REGISTER_TEST(CastManagerTest, false)
