#include <QtTest/QtTest>
#include "PlainTestSuite.h"
// add necessary includes here
#include "BeginToExposePrivateMember.h"
#include "StudiosManager.h"
#include "EndToExposePrivateMember.h"
#include "FileTool.h"

#include <mockcpp/mokc.h>
#include <mockcpp/GlobalMockObject.h>
#include <mockcpp/MockObject.h>
#include <mockcpp/MockObjectHelper.h>
USING_MOCKCPP_NS

    class StudiosManagerTest : public PlainTestSuite {
  Q_OBJECT
public:
  StudiosManager& studioMgr = StudiosManager::getInst();

private slots:
  void init() {
    GlobalMockObject::reset();
    studioMgr.clear();
  }

  void cleanup() {
    GlobalMockObject::verify();
  }

  void InitializeImpl_ok() {
    // 文件不存在
    studioMgr.InitializeImpl("inexist/VendorListFile.txt", "inexist/VendorAllowMononymListFile.txt");
    QCOMPARE(studioMgr.count(), 0);

    // mock文件存在
    MOCKER(FileTool::StringTextReader)
        .expects(exactly(2))
        .will(returnValue(QString{"warner bros\tWarnerBros\n"
                                  "warnerbros\tWarnerBros\n"}))
        .then(returnValue(QString{"MarvelFilms\n"}));
    studioMgr.InitializeImpl("exist/VendorListFile.txt", "exist/VendorAllowMononymListFile.txt");
    const TVendorInfoData expectData {
                                     TNameConverterTbl{
                                                       {"warner bros", "WarnerBros"},
                                                       {"warnerbros", "WarnerBros"},
                                                       },
                                     TNameAllowMononymSet{"marvelfilms"},
                                     };
    QCOMPARE(studioMgr.count(), 2 + 1 + 1); // 中间是标准名
    QCOMPARE(expectData.size(), 2 + 1 + 1);
    const TVendorInfoData& actualData = studioMgr.ProStudioMap();
    QCOMPARE(actualData, expectData);
    QCOMPARE(expectData.stdNameSet, (QSet<QString>{"WarnerBros"}));


    QVERIFY(studioMgr.isStudioAlloweMononymActor("MarvelFilms"));
    QVERIFY(studioMgr.isStudioAlloweMononymActor("marvelfilms"));

    QVERIFY(!studioMgr.isStudioAlloweMononymActor("WarnerBros"));
    QVERIFY(!studioMgr.isStudioAlloweMononymActor("Warner Bros"));
  }

  void ForceReloadImpl_ok() {
    QCOMPARE(studioMgr.count(), 0 + 0 + 0); // 中间是标准名

    // mock文件存在
    MOCKER(FileTool::StringTextReader)
        .expects(exactly(2))
        .will(returnValue(QString{"warner bros\tWarnerBros\n"
                                  "warnerbros\tWarnerBros\n"}))
        .then(returnValue(QString{"MarvelFilms\n"}));
    const TVendorInfoData expectData {
                                     TNameConverterTbl{
                                                       {"warner bros", "WarnerBros"},
                                                       {"warnerbros", "WarnerBros"},
                                                       },
                                     TNameAllowMononymSet{"marvelfilms"},
                                     };
    std::pair<int, int> cntDelta = studioMgr.ForceReloadImpl();
    QCOMPARE(studioMgr.count(), 2 + 1 + 1); // 中间是标准名
    QCOMPARE(expectData.size(), 2 + 1 + 1);
    QCOMPARE(cntDelta, std::make_pair(2 - 0, 1 - 0));
  }

  void vendor_name_in_different_section_ok() {
    // precondition
    QCOMPARE(studioMgr.count(), 0);
    MOCKER(FileTool::StringTextReader)
        .expects(exactly(2))
        .will(returnValue(QString{"realmadridcf\tRealMadridCF\n"
                                  "real madrid cf\tRealMadridCF\n"
                                  "juventus\tJuventus\n"}))
        .then(returnValue(QString{"MarvelFilms\n"
                                  "random studio\n"
                                  "randomstudio\n"}));
    studioMgr.InitializeImpl("exist/1.txt", "exist/2.txt");
    QCOMPARE(studioMgr.count(), 3 + 2 + 3);

    // 厂商名可以出现在文件名中的任何位置
    // 按照先从首段， 再从DVD前， 再从最多词数， 最后出现位置最前 顺序查找

    // 有冗余前置字符, 有冗余括号
    // [FFL], [FL], [GT]
    std::pair<int, int> vendorRange{-1, -1};
    QCOMPARE(studioMgr("[FFL] Real Madrid CF - Raphaël Varane, Kaka", vendorRange), "RealMadridCF");
    QCOMPARE(QString{  "[FFL] Real Madrid CF - Raphaël Varane, Kaka"}.mid(vendorRange.first, vendorRange.second-vendorRange.first), "Real Madrid CF");
    QCOMPARE(studioMgr("(Real Madrid CF) - Raphaël Varane, Kaka", vendorRange), "RealMadridCF");
    QCOMPARE(QString{  "(Real Madrid CF) - Raphaël Varane, Kaka"}.mid(vendorRange.first, vendorRange.second-vendorRange.first), "Real Madrid CF");
    QCOMPARE(studioMgr("[Real Madrid CF] - Raphaël Varane, Kaka", vendorRange), "RealMadridCF");
    QCOMPARE(QString{  "[Real Madrid CF] - Raphaël Varane, Kaka"}.mid(vendorRange.first, vendorRange.second-vendorRange.first), "Real Madrid CF");
    QCOMPARE(studioMgr("{Real Madrid CF} - Raphaël Varane, Kaka", vendorRange), "RealMadridCF");
    QCOMPARE(QString{  "{Real Madrid CF} - Raphaël Varane, Kaka"}.mid(vendorRange.first, vendorRange.second-vendorRange.first), "Real Madrid CF");

    // 厂商名在首部
    QCOMPARE(studioMgr("RealMadridCF - Raphaël Varane, Kaka", vendorRange), "RealMadridCF");
    QCOMPARE(QString{  "RealMadridCF - Raphaël Varane, Kaka"}.mid(vendorRange.first, vendorRange.second-vendorRange.first), "RealMadridCF");
    QCOMPARE(studioMgr("Real Madrid CF - Raphaël Varane, Cristiano Ronaldo, Álvaro Morata", vendorRange), "RealMadridCF");
    QCOMPARE(QString{  "Real Madrid CF - Raphaël Varane, Cristiano Ronaldo, Álvaro Morata"}.mid(vendorRange.first, vendorRange.second-vendorRange.first), "Real Madrid CF");

    // 文件名中含有 DVD字样
    QCOMPARE(studioMgr("juventus - Cristiano Ronaldo, Kaka - RealMadridCF DVD", vendorRange), "Juventus");
    QCOMPARE(QString{  "juventus - Cristiano Ronaldo, Kaka - RealMadridCF DVD"}.mid(vendorRange.first, vendorRange.second-vendorRange.first), "juventus");
    QCOMPARE(studioMgr("Cristiano Ronaldo, Álvaro Morata, Kaka - juventus 1997 - RealMadridCF DVD", vendorRange), "RealMadridCF");
    QCOMPARE(QString{  "Cristiano Ronaldo, Álvaro Morata, Kaka - juventus 1997 - RealMadridCF DVD"}.mid(vendorRange.first, vendorRange.second-vendorRange.first), "RealMadridCF");
    QCOMPARE(studioMgr("juventus 1997 - Cristiano Ronaldo, Kaka - RealMadridCF DVD", vendorRange), "RealMadridCF");
    QCOMPARE(QString{  "juventus 1997 - Cristiano Ronaldo, Kaka - RealMadridCF DVD"}.mid(vendorRange.first, vendorRange.second-vendorRange.first), "RealMadridCF");

    // 厂商名在尾部
    QCOMPARE(studioMgr("Raphaël Varane, Kaka - RealMadridCF", vendorRange), "RealMadridCF");
    QCOMPARE(QString{  "Raphaël Varane, Kaka - RealMadridCF"}.mid(vendorRange.first, vendorRange.second-vendorRange.first), "RealMadridCF");
    QCOMPARE(studioMgr("Raphaël Varane, Cristiano Ronaldo, Álvaro Morata - Real Madrid CF", vendorRange), "RealMadridCF");
    QCOMPARE(QString{  "Raphaël Varane, Cristiano Ronaldo, Álvaro Morata - Real Madrid CF"}.mid(vendorRange.first, vendorRange.second-vendorRange.first), "Real Madrid CF");

    // 厂商名在中间部分
    QCOMPARE(studioMgr("Raphaël Varane - RealMadridCF - Kaka", vendorRange), "RealMadridCF");
    QCOMPARE(QString{  "Raphaël Varane - RealMadridCF - Kaka"}.mid(vendorRange.first, vendorRange.second-vendorRange.first), "RealMadridCF");
    QCOMPARE(studioMgr("Raphaël Varane - Real Madrid CF - Cristiano Ronaldo, Álvaro Morata", vendorRange), "RealMadridCF");
    QCOMPARE(QString{  "Raphaël Varane - Real Madrid CF - Cristiano Ronaldo, Álvaro Morata"}.mid(vendorRange.first, vendorRange.second-vendorRange.first), "Real Madrid CF");

    // 不在表中, 视作无厂商
    QCOMPARE(studioMgr("Bayern Munich - Thomas Müller, Robert Lewandowski", vendorRange), "");
    QCOMPARE(vendorRange, std::make_pair(-1, -1));
  }

  void GetCoarseStudioNames_ok() {
    QCOMPARE(studioMgr.count(), 0);
    MOCKER(FileTool::StringTextReader)
        .expects(exactly(2))
        .will(returnValue(QString{"realmadridxx\tRealMadridXX\n"
                                  "real madrid xx\tRealMadridXX\n"
                                  "schalke04\tSchalke04\n"
                                  "schalke 04\tSchalke04\n"
                                  "my 3 gifts\tMy3Gifts\n"
                                  "my3gifts\tMy3Gifts\n"}))
        .then(returnValue(QString{"randon studio\n"
                                  "randonstudio"}));
    studioMgr.InitializeImpl("exist/1.txt", "exist/2.txt");
    QCOMPARE(studioMgr.count(), 6 + 3 + 2);

    // FC Bayern Munich here not support
    // FC Barcelona here not support
    QSet<QString> fromList;
    QSet<QString> expectStudiosName;

    // 拆分:
    // 字母和数字交界处
    // 小写紧跟大写字母
    // 数字紧跟大写字母

    // GetCoarseStudioNames name ok
    expectStudiosName = QSet<QString>{"realmadridxx", "real madrid xx"};
    fromList = studioMgr.GetCoarseStudioNames("RealMadridXX");
    QCOMPARE(expectStudiosName, fromList);

    expectStudiosName = QSet<QString>{"schalke04", "schalke 04"};
    fromList = studioMgr.GetCoarseStudioNames("Schalke04");
    QCOMPARE(expectStudiosName, fromList);

    expectStudiosName = QSet<QString>{"alreadylowercase"};
    fromList = studioMgr.GetCoarseStudioNames("alreadylowercase");
    QCOMPARE(expectStudiosName, fromList);

    // hint studio name ok
    std::pair<int, int> vendorRange{-1, -1};
    QCOMPARE(studioMgr("Schalke 04 - no matter whom", vendorRange), "Schalke04");
    QCOMPARE(studioMgr("schalke 04 - no matter whom", vendorRange), "Schalke04");
    QCOMPARE(studioMgr("schalke04 - no matter whom", vendorRange), "Schalke04");
    QCOMPARE(studioMgr("Schalke04 - no matter whom", vendorRange), "Schalke04");

    QCOMPARE(studioMgr("Real Madrid XX - Kaka & Cristinao Ronaldo", vendorRange), "RealMadridXX");
    QCOMPARE(studioMgr("real madrid xx - Kaka & Cristinao Ronaldo", vendorRange), "RealMadridXX");
    QCOMPARE(studioMgr("RealMadridXX - Kaka & Cristinao Ronaldo", vendorRange), "RealMadridXX");

    QCOMPARE(studioMgr("my 3 gifts - Henry Cavill", vendorRange), "My3Gifts");
    QCOMPARE(studioMgr("My3Gifts - Henry Cavill", vendorRange), "My3Gifts");
    QCOMPARE(studioMgr("my3gifts - Henry Cavill", vendorRange), "My3Gifts");

    // with prefix still should ok
    QCOMPARE(studioMgr("[FFL]my 3 gifts - Henry Cavill", vendorRange), "My3Gifts");
    QCOMPARE(studioMgr("[FL]My3Gifts - Henry Cavill", vendorRange), "My3Gifts");
    QCOMPARE(studioMgr("[GT]my3gifts - Henry Cavill", vendorRange), "My3Gifts");

    // studio not int table, return ""
    QCOMPARE(studioMgr("StudioNotInDict - Henry Cavill", vendorRange), "");
    QCOMPARE(studioMgr("01234567890123456789012 - Henry Cavill", vendorRange), "");
    QCOMPARE(studioMgr("01234567890123456789012 Henry Cavill", vendorRange), "");
  }

  void StudioIncrement_WriteIntoLocalDictionaryFiles_ok() {
    TVendorInfoData initData {
                             TNameConverterTbl{
                                               {"warner bros", "WarnerBros"},
                                               {"warnerbros", "WarnerBros"},
                                               },
                             TNameAllowMononymSet{"marvelfilms"},
                             };
    studioMgr.ProStudioMap().swap(initData);

    TNameConverterTbl increments;
    // RealMadridXX 增量+2, stdNameSet也要同步增量+1
    QCOMPARE(studioMgr.StudioIncrement(increments, "RealMadridXX"), 2);
    const TNameConverterTbl expectIncrement1 {
                                             {"realmadridxx", "RealMadridXX"},
                                             {"real madrid xx", "RealMadridXX"},
                                             };
    QCOMPARE(increments, expectIncrement1);
    QCOMPARE(studioMgr.ProStudioMap().stdNameSet, (TNameAllowMononymSet{"WarnerBros", "RealMadridXX"}));
    QCOMPARE(studioMgr.ProStudioMap(), (TVendorInfoData {
                                                        TNameConverterTbl{
                                                                          {"warner bros", "WarnerBros"},
                                                                          {"warnerbros", "WarnerBros"},
                                                                          {"realmadridxx", "RealMadridXX"},
                                                                          {"real madrid xx", "RealMadridXX"},
                                                                          },
                                                        TNameAllowMononymSet{"marvelfilms"},
                                                        }));

    // MarvelFilms 增量+2, stdNameSet也要同步增量+1
    QCOMPARE(studioMgr.StudioIncrement(increments, "MarvelFilms"), 2);
    const TNameConverterTbl expectTotalIncrement {
                                                 {"realmadridxx", "RealMadridXX"},
                                                 {"real madrid xx", "RealMadridXX"},
                                                 {"marvelfilms", "MarvelFilms"},
                                                 {"marvel films", "MarvelFilms"},
                                                 };
    QCOMPARE(increments, expectTotalIncrement);

    QCOMPARE(studioMgr.ProStudioMap().stdNameSet, (TNameAllowMononymSet{"WarnerBros", "RealMadridXX", "MarvelFilms"}));
    QCOMPARE(studioMgr.ProStudioMap(), (TVendorInfoData {
                                                        TNameConverterTbl{
                                                                          {"warner bros", "WarnerBros"},
                                                                          {"warnerbros", "WarnerBros"},
                                                                          {"realmadridxx", "RealMadridXX"},
                                                                          {"real madrid xx", "RealMadridXX"},
                                                                          {"marvelfilms", "MarvelFilms"},
                                                                          {"marvel films", "MarvelFilms"},
                                                                          },
                                                        TNameAllowMononymSet{"marvelfilms"},
                                                        }));

    QString buffer;
    const QIODevice::OpenMode mode{QIODevice::OpenModeFlag::WriteOnly | QIODevice::OpenModeFlag::Append};
    MOCKER(FileTool::StringTextWriter)
        .expects(exactly(1))
        .with(eq(studioMgr.mLocalFilePath), spy(buffer), eq(mode))
        .will(returnValue(true));

    QCOMPARE(studioMgr.WriteIntoLocalDictionaryFiles(increments), increments.size());

    QVERIFY(buffer.contains("realmadridxx\tRealMadridXX\n"));
    QVERIFY(buffer.contains("real madrid xx\tRealMadridXX\n"));
    QVERIFY(buffer.contains("marvelfilms\tMarvelFilms\n"));
    QVERIFY(buffer.contains("marvel films\tMarvelFilms\n"));
  }
};

#include "StudiosManagerTest.moc"
REGISTER_TEST(StudiosManagerTest, false)
