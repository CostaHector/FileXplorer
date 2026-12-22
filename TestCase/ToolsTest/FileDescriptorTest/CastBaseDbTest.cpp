#include <QtTest/QtTest>
#include "PlainTestSuite.h"

#include "BeginToExposePrivateMember.h"
#include "CastBaseDb.h"
#include "EndToExposePrivateMember.h"

#include "TDir.h"
#include "PublicVariable.h"
#include "PublicStringMacro.h"
#include "StringTool.h"
#include "CastPsonFileHelper.h"

#include <QMap>
#include <QSqlRecord>
#include <QSqlField>

using namespace CastPsonFileHelper;
struct CastStructureProperty {
  QString ori;
  QSet<QString> imgsStr;
  int rate;
};

class CastBaseDbTest : public PlainTestSuite {
  Q_OBJECT
public:
  CastBaseDbTest() : PlainTestSuite{} {}
  TDir mDir;
  QString dbName{mDir.itemPath("PERF.db")};
  QString imgHostPath{mDir.path()};

  /* file system structure
root: PerfImgHost, subitems as follow
Music
  Ricky Martin
    Ricky Martin.jpg
    Ricky Martin.pson 10
Movie
  Chris Evans
    Chris Evans.jpg
    Chris Evans 2.jpg
    Chris Evans.pson   9
  Hugh Jackman
    Hugh Jackman.jpg
    Hugh Jackman.pson  8
  Kaka
    Kaka.jpg
    Kaka.pson          10
escape folder
  not allowed img.jpg
*/
  const QList<FsNodeEntry> mNodeEntries//
      {
       {"Music/Ricky Martin/Ricky Martin.jpg", false, ""},
       {"Music/Ricky Martin/Ricky Martin.pson", false, CastValues2PsonStr("Ricky Martin", 10, "", "", "Music", -1, -1, "nation", "", "", "Ricky Martin.jpg", "")},

       {"Movie/Chris Evans/Chris Evans.jpg", false, ""},
       {"Movie/Chris Evans/Chris Evans 2.jpg", false, ""},
       {"Movie/Chris Evans/Chris Evans.pson", false, CastValues2PsonStr("Chris Evans", 9, "", "", "Movie", -1, -1, "nation", "", "", "Chris Evans 2.jpg\nChris Evans.jpg", "")},

       {"Movie/Hugh Jackman/Hugh Jackman.jpg", false, ""},
       {"Movie/Hugh Jackman/Hugh Jackman.pson", false, CastValues2PsonStr("Hugh Jackman", 8, "", "", "Movie", -1, -1, "nation", "", "", "Hugh Jackman.jpg", "")},

       {"Movie/Kaka/Kaka.jpg", false, ""},
       {"Movie/Kaka/Kaka.pson", false, CastValues2PsonStr("Kaka", 10, "", "", "Movie", -1, -1, "nation", "", "", "Kaka.jpg", "")},

       {"escape folder/not allowed img.jpg", false, ""},
       };

  const QMap<QString, CastStructureProperty> gExpectName2Property //
      {
       {"Kaka", {"Movie", QSet<QString>{"Kaka.jpg"}, 10}},
       {"Chris Evans", {"Movie", QSet<QString>{"Chris Evans.jpg", "Chris Evans 2.jpg"}, 9}},
       {"Hugh Jackman", {"Movie", QSet<QString>{"Hugh Jackman.jpg"}, 8}},
       {"Ricky Martin", {"Music", QSet<QString>{"Ricky Martin.jpg"}, 10}},
       };

  const QString mPerfAkaMultiLineText {
      "Kaka|Ricardo Izecson dos Santos Leite\n"
      "Chris Evans,Cevans and Christopher Robert Evans\n"
      "Hugh Jackman, Wolverine\n"
      "Ricky Martin, Enrique Martin Morales"
  };
  // itself
  const QMap<QString, QString> mPerf2AkaMaps // 4
      { //
       {"Kaka", "Ricardo Izecson dos Santos Leite"},
       {"Chris Evans", "Cevans,Christopher Robert Evans"},
       {"Hugh Jackman", "Wolverine"},
       {"Ricky Martin", "Enrique Martin Morales"},
       };
  // others
  const QString mPerfOtherOrNoneAkaMultiLineText {
      "Chris Evans, Captain America\n"
      "Hugh Jackman\n"
      "Ricky Martin, Enrique Martin Morales\n"
      "Jake Gyllenhaal,Jacob Benjamin Gyllenhaal\n"
      "Brad Pitt,William Bradley Pitt\n"
      "Frank Grillo,Crossbones"
  };
  const QMap<QString, QString> mPerf2OtherAkaMaps // 6
      { //
      {"Chris Evans", "Captain America"},
      {"Hugh Jackman", ""},
      {"Ricky Martin", "Enrique Martin Morales"},
      {"Jake Gyllenhaal", "Jacob Benjamin Gyllenhaal"},
      {"Brad Pitt", "William Bradley Pitt"},
      {"Frank Grillo", "Crossbones"}
      };
private slots:

  void initTestCase() {
    QVERIFY(mDir.IsValid());
    QCOMPARE(mDir.createEntries(mNodeEntries), mNodeEntries.size());
  }

  void ParseFreqName2AkaNameList_ok() {
    QVERIFY(CastBaseDb::ParseFreqName2AkaNameList("").isEmpty());
    QVERIFY(CastBaseDb::ParseFreqName2AkaNameList("\n\n\n").isEmpty());

    const QList<CastBaseDb::stCastNeedInsert> expectsExample1//
        {
         CastBaseDb::stCastNeedInsert{"Guardiola", "", CastDbModelField::DEFAULT_ORI},
         CastBaseDb::stCastNeedInsert{"Hugh Jackman", "", CastDbModelField::DEFAULT_ORI},
         };
    QCOMPARE(CastBaseDb::ParseFreqName2AkaNameList(R"(Guardiola
    Hugh Jackman)"), expectsExample1);

    const QList<CastBaseDb::stCastNeedInsert> expectsExample2//
        {
         CastBaseDb::stCastNeedInsert{"Guardiola", "Pep", CastDbModelField::DEFAULT_ORI},
         CastBaseDb::stCastNeedInsert{"Hugh Jackman", "Wolverine", CastDbModelField::DEFAULT_ORI},
         };
    QCOMPARE(CastBaseDb::ParseFreqName2AkaNameList(R"(Guardiola, Pep
    Hugh Jackman, Wolverine)"), expectsExample2);

    const QList<CastBaseDb::stCastNeedInsert> expectsExample3 //
        {
         CastBaseDb::stCastNeedInsert{"Guardiola", "Pep,GD", "Football"},
         CastBaseDb::stCastNeedInsert{"Hugh Jackman", "Wolverine", "Movie"},
         };
    QCOMPARE(CastBaseDb::ParseFreqName2AkaNameList(R"(Guardiola, Pep, GD;Football
    Hugh Jackman, Wolverine;Movie)"), expectsExample3);
  }

  void ReadFromUserInputSentence_ok() {
    // precondition
    if (QFile{dbName}.exists()) {
      QVERIFY(QFile{dbName}.remove());
    }

    CastBaseDb perfDb{dbName, "PERF_CONNECTION"};
    QVERIFY(perfDb.CreateDatabase());
    QVERIFY(perfDb.CreateTable(DB_TABLE::PERFORMERS, CastBaseDb::CREATE_PERF_TABLE_TEMPLATE));
    QVERIFY(QFile::exists(dbName));

    // procedure
    // 1. add from 4 lines text
    QCOMPARE(perfDb.AppendCastFromMultiLineInput(mPerfAkaMultiLineText), 4);
    // 2. add from other 6 lines text
    QCOMPARE(perfDb.AppendCastFromMultiLineInput(mPerfOtherOrNoneAkaMultiLineText), 6);
    // INSERT INTO ON CONFLICT SET used in AppendCastFromMultiLineInput when PRIMARY KEY CONFLICTS, aka get updated

    const auto& oldMap = mPerf2AkaMaps;
    const auto& newMap = mPerf2OtherAkaMaps;

    QList<QSqlRecord> records;
    QVERIFY(perfDb.QueryForTest("SELECT * from " + DB_TABLE::PERFORMERS, records));
    for (const auto& record : records) {
      const QString castName{record.value(CastDbModelField::Name).toString()};
      const QString akaNames{record.value(CastDbModelField::ALIAS).toString()};
      const QString ori{record.value(CastDbModelField::Ori).toString()};
      if (newMap.contains(castName)) {
        QCOMPARE(newMap[castName], akaNames);
      } else if (oldMap.contains(castName)) {  // only newMap not exists this one, we consider oldMap
        QCOMPARE(oldMap[castName], akaNames);
      } else {
        QVERIFY2(false, qPrintable(castName));
      }
    }
  }

  void ReadFromImageHost_ok() { // from local file system structure
    // precondition
    if (QFile{dbName}.exists()) {
      QVERIFY(QFile{dbName}.remove());
    }
    CastBaseDb perfDb{dbName, "PERF_CONNECTION"};
    QVERIFY(perfDb.CreateDatabase());
    QVERIFY(perfDb.CreateTable(DB_TABLE::PERFORMERS, CastBaseDb::CREATE_PERF_TABLE_TEMPLATE));
    QVERIFY(QFile::exists(dbName));

    // procedure
    // "escape folder" should not in table
    QCOMPARE(perfDb.ReadFromImageHost(imgHostPath), 4);
    QList<QSqlRecord> records;
    QVERIFY(perfDb.QueryForTest("SELECT * from " + DB_TABLE::PERFORMERS, records));
    QCOMPARE(records.size(), 4);

    for (const auto& record : records) {
      const QString castName = record.value(CastDbModelField::Name).toString();
      const auto it = gExpectName2Property.find(castName);
      QVERIFY2(it != gExpectName2Property.cend(), qPrintable(castName));

      QCOMPARE(record.value(CastDbModelField::Ori).toString(), it->ori);

      const QStringList actualImgsLst = record.value(CastDbModelField::Imgs).toString().split(StringTool::PERFS_VIDS_IMGS_SPLIT_CHAR);
      QSet<QString> actualImgsSet{actualImgsLst.cbegin(), actualImgsLst.cend()};
      QCOMPARE(actualImgsSet, it->imgsStr);
    }
  }

  void LoadFromPJsonFile_ok() { // from local file system pson file
    // precondition
    if (QFile{dbName}.exists()) {
      QVERIFY(QFile{dbName}.remove());
    }
    CastBaseDb perfDb{dbName, "PERF_CONNECTION"};
    QVERIFY(perfDb.CreateDatabase());
    QVERIFY(perfDb.CreateTable(DB_TABLE::PERFORMERS, CastBaseDb::CREATE_PERF_TABLE_TEMPLATE));
    QVERIFY(QFile::exists(dbName));

    // procedure
    QCOMPARE(perfDb.LoadFromPsonFile(imgHostPath), 4);
    // load again, replace into will always ok
    QCOMPARE(perfDb.LoadFromPsonFile(imgHostPath), 4);

    QSet<QString> pkNames;
    {
      using namespace CastDbModelField;
      QVERIFY(perfDb.QueryPK(DB_TABLE::PERFORMERS, ENUM_2_STR(Name), pkNames));
    }
    QSet<QString> expectNames{"Kaka", "Chris Evans", "Hugh Jackman", "Ricky Martin"};
    QCOMPARE(pkNames, expectNames);

    QList<QSqlRecord> records;
    QVERIFY(perfDb.QueryForTest("SELECT * from " + DB_TABLE::PERFORMERS, records));
    QCOMPARE(records.size(), 4);

    for (const auto& record : records) {
      const QString castName = record.value(CastDbModelField::Name).toString();
      auto it = gExpectName2Property.find(castName);
      QVERIFY2(it != gExpectName2Property.cend(), qPrintable(castName));

      QCOMPARE(record.value(CastDbModelField::Ori).toString(), it->ori);

      const QStringList actualImgsLst = record.value(CastDbModelField::Imgs).toString().split(StringTool::PERFS_VIDS_IMGS_SPLIT_CHAR);
      QSet<QString> actualImgsSet{actualImgsLst.cbegin(), actualImgsLst.cend()};
      QCOMPARE(actualImgsSet, it->imgsStr);

      QCOMPARE(record.value(CastDbModelField::Rate).toInt(), it->rate);
    }
  }

  void CheckRecordIfEqual_ok() {
    using namespace CastDbModelField;
    // 1. folder not exist should skip update
    const QString castChrisHemsworthFolderPath{imgHostPath + "/Movie/Chris Hemsworth"};
    QVERIFY2(!QDir{castChrisHemsworthFolderPath}.exists(), "Precondition: Chris Hemsworth path should not exist");
    QCOMPARE(CastBaseDb::GetImgsFieldNewValue(imgHostPath + "/Movie", "Chris Hemsworth"), ""); // path no exist

    // 2. folder exist should update img fields only
    const QString castChrisEvansFolderPath{imgHostPath + "/Movie/Chris Evans"};
    QVERIFY2(QDir{castChrisEvansFolderPath}.exists(), "Precondition: Chris Evans path should not exist");
    const QString newImgsFieldValue = CastBaseDb::GetImgsFieldNewValue(imgHostPath + "/Movie", "Chris Evans");
    QVERIFY(newImgsFieldValue == "Chris Evans.jpg\nChris Evans 2.jpg" || newImgsFieldValue == "Chris Evans 2.jpg\nChris Evans.jpg");
  }
};

#include "CastBaseDbTest.moc"
REGISTER_TEST(CastBaseDbTest, false)
