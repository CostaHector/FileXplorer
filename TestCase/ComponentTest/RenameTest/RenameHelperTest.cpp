#include <QCoreApplication>
#include <QtTest>
#include "PlainTestSuite.h"
#include "RenameHelper.h"
using namespace RenameHelper;

namespace RenameHelper {
QString SecondaryName2PrimaryName(const QString& sentence, int minWords, int maxWords, const QHash<QString, QString>& secondary2primary);
}

class RenameHelperTest : public PlainTestSuite {
  Q_OBJECT
public:
  using PlainTestSuite::PlainTestSuite;
private slots:
  void SpecialDigitReplace2Char_ok() {
    QStringList replaceeList{"l0ve",
                             "ne1ghbor",
                             "h4rd w0rk"};
    QStringList expectList{"love", "neighbor", "hard work"};
    QStringList ansLst = SpecialDigitReplace2Char(replaceeList);
    QCOMPARE(ansLst, expectList);
  }

  void ReplaceRename_invalid_failed() {
    {
      QStringList replaceeList {
          "AAAAAAA",
          "aaaaaaa",
          "0000000",
      };
      QRegularExpression invalidRegex{"[A-Za-z0-9{0,9}"};  // invalid
      QVERIFY(!invalidRegex.isValid());
      QString newString{"X"};
      QStringList actualLst = ReplaceRename(replaceeList, invalidRegex, newString);
      QVERIFY(actualLst.isEmpty());

      QVERIFY(ReplaceRename({}, invalidRegex, "B").isEmpty());
    }

    {
      QVERIFY(ReplaceRename({}, "A", "B", true).isEmpty());
      QVERIFY(ReplaceRename({"AAA", "BBB"}, "", "B", true).isEmpty());
      QVERIFY(ReplaceRename({}, "A", "B", true).isEmpty());
    }
  }

  void ReplaceRename_regex_valid_match_ok() {
    QStringList replaceeList {
        "AAAAAAA",
        "aaaaaaa",
        "0000000",
    };
    QString newString{"X"};
    {
      QRegularExpression invalidRepRegex{"[A-Za-z0-9{0,9}"};  // invalid
      QStringList actualLst = ReplaceRename(replaceeList, invalidRepRegex, newString);
      QVERIFY(actualLst.isEmpty());
    }

    {
      QStringList expectList {
          "X",
          "X",
          "X",
      };
      QRegularExpression repRegex{"[A-Za-z0-9]{1,7}"};
      QVERIFY(repRegex.isValid());

      QStringList actualLst = ReplaceRename(replaceeList, repRegex, newString);
      QCOMPARE(actualLst, expectList);
    }

    {
      QRegularExpression repRegex("^(.*?)$");
      QVERIFY(repRegex.isValid());

      QString beforeName {"FS 001"};
      QString newString{R"(FusionSphere \1 front)"};
      QCOMPARE(beforeName.replace(repRegex, newString), "FusionSphere FS 001 front");

      QStringList expectList {
          "FusionSphere AAAAAAA front",
          "FusionSphere aaaaaaa front",
          "FusionSphere 0000000 front",
      };
      QStringList actualLst = ReplaceRename(replaceeList, repRegex, newString);
      QCOMPARE(actualLst, expectList);
    }
  }

  void ReplaceRename_Case_ok() {
    QStringList replaceeList {
        "la - hello world",
        "map - nice T-Shirt",
        "LA - not bad",
    };
    QStringList expectListCaseSensitive {
        "LosAngle - hello world",
        "map - nice T-Shirt",
        "LA - not bad"
    };
    QStringList expectListCaseInsensitive {
        "LosAngle - hello world",
        "map - nice T-Shirt",
        "LosAngle - not bad"
    };
    QString oldString{"la"};
    QString newString{"LosAngle"};
    QCOMPARE(ReplaceRename(replaceeList, oldString, newString, true), expectListCaseSensitive);    // 大小写敏感
    QCOMPARE(ReplaceRename(replaceeList, oldString, newString, false), expectListCaseInsensitive); // 大小写不敏感

    QRegularExpression repRegexCaseSensive{oldString};
    QRegularExpression repRegexCaseInsensive{repRegexCaseSensive};
    repRegexCaseInsensive.setPatternOptions(QRegularExpression::PatternOption::CaseInsensitiveOption);
    QCOMPARE(ReplaceRename(replaceeList, repRegexCaseSensive, newString), expectListCaseSensitive);    // 大小写敏感
    QCOMPARE(ReplaceRename(replaceeList, repRegexCaseInsensive, newString), expectListCaseInsensitive);    // 大小写不敏感
  }

  void NumerizeReplace_with_extension_startIndx_0_CommonExtCounter_ok() {
    QStringList replaceeList;
    replaceeList << "A"
                 << "A";
    QStringList suffixs;
    suffixs << ".jpeg"
            << ".jpg";
    QStringList expectList; // 不同后缀共用同一个计数器, 序号也是唯一的
    expectList << "B (0)"
               << "B (1)";
    const QString baseName{"B"};
    const int startInd{0};
    const QString namePattern{" (%1)"};
    QStringList ansLst = NumerizeRename(replaceeList, suffixs, baseName, startInd, namePattern, false);
    QCOMPARE(ansLst, expectList);
  }

  void test_NumerizeReplace_with_extension_startIndx_0_uniqueExtCounter_ok() {
    QStringList replaceeList;
    replaceeList << "la - hello world"
                 << "la - hello world 2"
                 << "la - hello world 3"
                 << "la - hello world"
                 << "la - hello world";
    QStringList suffixs;
    suffixs << ".mp4"
            << ".mp4"
            << ".mp4"
            << ".json"
            << ".jpeg";
    QStringList expectList; // 不同后缀用不同计数器, 序号可以重复
    expectList << "LosAngle - hello world (0)"
               << "LosAngle - hello world (1)"
               << "LosAngle - hello world (2)"
               << "LosAngle - hello world"
               << "LosAngle - hello world";
    const QString& baseName{"LosAngle - hello world"};
    const int startInd{0};
    const QString& namePattern{" (%1)"};
    QStringList ansLst = NumerizeRename(replaceeList, suffixs, baseName, startInd, namePattern, true);
    QCOMPARE(ansLst, expectList);
  }

  void test_NumerizeReplace_startIndx_99_filled_with_0_uniqueExtCounter_ok() {
    QStringList replaceeList;
    replaceeList << "la - hello world 99"
                 << "la - hello world 10"
                 << "la - hello world"
                 << "la - hello world";
    QStringList suffixs;
    suffixs << ".mp4"
            << ".mp4"
            << ".json"
            << ".jpeg";
    QStringList expectList;
    expectList << "LosAngle - hello world 099"
               << "LosAngle - hello world 100"
               << "LosAngle - hello world"
               << "LosAngle - hello world";
    const QString& baseName{"LosAngle - hello world"};
    const int startInd{99};
    const QString& namePattern{" %1"};
    QStringList ansLst = NumerizeRename(replaceeList, suffixs, baseName, startInd, namePattern, true);
    QCOMPARE(ansLst, expectList);
  }

  void test_NumerizeReplace_startIndx_1_with_extension() {
    QStringList replaceeList;
    replaceeList << "la - hello world.jpg"
                 << "la - hello world 1.json";
    QStringList suffixs;
    suffixs << ""
            << "";
    QStringList expectList;
    expectList << "LosAngle - hello world 0"
               << "LosAngle - hello world 1";
    const QString& baseName{"LosAngle - hello world"};
    const int startInd{0};
    const QString& namePattern{" %1"};
    QStringList ansLst = NumerizeRename(replaceeList, suffixs, baseName, startInd, namePattern);
    QCOMPARE(ansLst, expectList);
  }

  void test_NumerizeReplace_1_item_no_need_add_number() {
    QStringList replaceeList {"la - hello world.jpg"};
    QStringList suffixs {""};
    QStringList expectList {"LosAngle - hello world"};
    QString baseName {"LosAngle - hello world"};
    const int startInd{22};
    const QString& namePattern{" %1"};
    QStringList ansLst = NumerizeRename(replaceeList, suffixs, baseName, startInd, namePattern);
    QCOMPARE(ansLst, expectList);
  }

  void test_InsertRename_push_front_ok() {
    QStringList replaceeList;
    replaceeList << "la - hello world 99"
                 << "la - hello world 10"
                 << "la - hello world"
                 << "la - hello world";
    QStringList expectList;
    expectList << "Moviela - hello world 99"
               << "Moviela - hello world 10"
               << "Moviela - hello world"
               << "Moviela - hello world";
    const QString insertString{"Movie"};
    const int insertAt{0};
    QStringList ansLst = InsertRename(replaceeList, insertString, insertAt);
    QCOMPARE(ansLst, expectList);
  }

  void test_InsertRename_push_back_ok() {
    QStringList replaceeList;
    replaceeList << "la - hello world 99"
                 << "la - hello world 10"
                 << "la - hello world"
                 << "la - hello world";
    QStringList expectList;
    expectList << "la - hello world 99Movie"
               << "la - hello world 10Movie"
               << "la - hello worldMovie"
               << "la - hello worldMovie";
    const QString insertString{"Movie"};
    const int insertAt{512};
    QStringList ansLst = InsertRename(replaceeList, insertString, insertAt);
    QCOMPARE(ansLst, expectList);
  }

  void test_InsertRename_insert_middle_ok() {
    QStringList replaceeList;
    replaceeList << "la - hello world 99"
                 << "la - hello world 10"
                 << "la - hello world"
                 << "la - hello world";
    QStringList expectList;
    expectList << "lMoviea - hello world 99"
               << "lMoviea - hello world 10"
               << "lMoviea - hello world"
               << "lMoviea - hello world";
    const QString insertString{"Movie"};
    const int insertAt{1};
    QStringList ansLst = InsertRename(replaceeList, insertString, insertAt);
    QCOMPARE(ansLst, expectList);
  }

  void test_InsertRename_push_back_after_extension_ok() {
    QStringList replaceeList;
    replaceeList << "la - hello world 99.jpg"
                 << "la - hello world 10.jpg"
                 << "la - hello world.jpg"
                 << "la - hello world.jpg";
    QStringList expectList;
    expectList << "la - hello world 99.jpgMovie"
               << "la - hello world 10.jpgMovie"
               << "la - hello world.jpgMovie"
               << "la - hello world.jpgMovie";
    const QString insertString{"Movie"};
    const int insertAt{512};
    QStringList ansLst = InsertRename(replaceeList, insertString, insertAt);
    QCOMPARE(ansLst, expectList);
  }

  void InsertRename_before_trailing_number() {
    const QStringList replaceeList {
        "abc 001",
        "test - 99",
        "simple name", // 末尾不带编号
        "demo 123",
    };
    const QStringList expectList {
        "abcMovie 001",
        "testMovie - 99",
        "simple nameMovie",
        "demoMovie 123",
    };

    const QString insertString{"Movie"};
    const int insertAt{-1}; // <0：末尾编号前插入，无编号则插到末尾
    QStringList ansLst = InsertRename(replaceeList, insertString, insertAt);
    QCOMPARE(ansLst, expectList);
  }

  void test_PrependParentFolderNameToFileName_skip() {
    QStringList parentFolders;
    QStringList completeNames;
    QStringList suffixs;
    QCOMPARE(PrependParentFolderNameToFileName(parentFolders, completeNames, suffixs), (QStringList{}));

    // elements count inequal
    parentFolders.push_back("path/to");
    completeNames.push_back("a");
    QCOMPARE(PrependParentFolderNameToFileName(parentFolders, completeNames, suffixs), (QStringList{}));

    // not a file
    suffixs.push_back("");
    QCOMPARE(PrependParentFolderNameToFileName(parentFolders, completeNames, suffixs), completeNames);
  }

  void test_PrependParentFolderNameToFileName_ok() {
    QStringList parentFolders{"Henry Cavill/Superman/post",//
        "Henry Cavill/Superman/post",//
        "Chris Evans/Captain/post",//
        "Chris Evans/Captain/post",//
    };
    QStringList completeNames{"HC 1", "HC 2", "CE", "CE 2"};
    QStringList suffixs{".jpg", ".jpeg", ".jpeg", ".jpeg"};
    QCOMPARE(PrependParentFolderNameToFileName(parentFolders, completeNames, suffixs), //
             (QStringList{
             "Henry Cavill Superman post HC 1",//
             "Henry Cavill Superman post HC 2",//
             "Chris Evans Captain post CE",//
             "Chris Evans Captain post CE 2",//
             }));
  }

  void SecondaryName2PrimaryName_ok() {
    QHash<QString, QString> sec2priTbl{{"steve", "Chris Evans"},
                                       {"captain america", "Chris Evans"},
                                       {"rond d'alembert", "Rond D'Alembert"},
                                       {"michael o'jumping", "Michael O'Jumping"},
                                       {"jeff lucas", "Jeff Lucas"},
                                       {"@jefflucas","Jeff Lucas"},
                                       };
    QCOMPARE(SecondaryName2PrimaryName("steve", 0, 3, sec2priTbl), "steve");
    QCOMPARE(SecondaryName2PrimaryName("steve", 1, 0, sec2priTbl), "steve");
    QCOMPARE(SecondaryName2PrimaryName("steve", 4, 3, sec2priTbl), "steve");


    QCOMPARE(SecondaryName2PrimaryName("steve", 1, 3, sec2priTbl), "Chris Evans");
    QCOMPARE(SecondaryName2PrimaryName("captain america", 1, 3, sec2priTbl), "Chris Evans");
    QCOMPARE(SecondaryName2PrimaryName("rond d'alembert", 1, 3, sec2priTbl), "Rond D'Alembert");
    QCOMPARE(SecondaryName2PrimaryName("@jefflucas", 1, 3, sec2priTbl), "Jeff Lucas");

    QCOMPARE(SecondaryName2PrimaryName("Steve rond d'alembert", 1, 3, sec2priTbl), "Chris Evans Rond D'Alembert");
    QCOMPARE(SecondaryName2PrimaryName("Steve, rond d'alembert", 1, 3, sec2priTbl), "Chris Evans, Rond D'Alembert");
    QCOMPARE(SecondaryName2PrimaryName("Steve. rond d'alembert", 1, 3, sec2priTbl), "Chris Evans. Rond D'Alembert");
    QCOMPARE(SecondaryName2PrimaryName("Steve & rond d'alembert", 1, 3, sec2priTbl), "Chris Evans & Rond D'Alembert");
    QCOMPARE(SecondaryName2PrimaryName("Steve and rond d'alembert", 1, 3, sec2priTbl), "Chris Evans and Rond D'Alembert");
    QCOMPARE(SecondaryName2PrimaryName("Steve's cat.", 1, 3, sec2priTbl), "Chris Evans's cat.");
    QCOMPARE(SecondaryName2PrimaryName("jeff lucas' cat.", 1, 3, sec2priTbl), "Jeff Lucas' cat.");

    QCOMPARE(SecondaryName2PrimaryName("Steve is one of my favorite movie star", 1, 3, sec2priTbl), "Chris Evans is one of my favorite movie star");
    QCOMPARE(SecondaryName2PrimaryName("Steve and Captain america are my favorite movie star", 1, 3, sec2priTbl), "Chris Evans and Chris Evans are my favorite movie star");
    QCOMPARE(SecondaryName2PrimaryName("rond d'alembert is a mathematician", 1, 3, sec2priTbl), "Rond D'Alembert is a mathematician");


    QCOMPARE(ReplaceSecondaryNameByPrimaryName({}, 4, 3, {}), (QStringList{}));
    QCOMPARE(ReplaceSecondaryNameByPrimaryName({}, 1, 0, {}), (QStringList{}));
    QCOMPARE(ReplaceSecondaryNameByPrimaryName({}, 0, 1, {}), (QStringList{}));
    QCOMPARE(ReplaceSecondaryNameByPrimaryName({}, 1, 3, {}), (QStringList{}));
    QCOMPARE(ReplaceSecondaryNameByPrimaryName(QStringList{"steve", "captain america", "rond d'alembert", "@jefflucas"}, 1, 3, sec2priTbl),
             (QStringList{"Chris Evans", "Chris Evans", "Rond D'Alembert", "Jeff Lucas"}));
  }
};

#include "RenameHelperTest.moc"
REGISTER_TEST(RenameHelperTest, false)
