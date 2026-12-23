#include <QtTest>
#include <QCoreApplication>
#include "OnScopeExit.h"
#include "PlainTestSuite.h"
#include "TDir.h"
#include "JsonHelper.h"
#include "JsonPr.h"
#include "CastManager.h"

#include "BeginToExposePrivateMember.h"
#include "StudiosManager.h"
#include "EndToExposePrivateMember.h"

#include "PathTool.h"
#include "JsonTestPrecoditionTools.h"
#include "FileTool.h"
#include "MD5Calculator.h"
#include "VideoDurationGetter.h"
#include "UserInteractiveMock.h"

#include <mockcpp/mokc.h>
#include <mockcpp/GlobalMockObject.h>
#include <mockcpp/MockObject.h>
#include <mockcpp/MockObjectHelper.h>
USING_MOCKCPP_NS

    class JsonPrTest : public PlainTestSuite {
  Q_OBJECT
public:
  TDir mTDir;
  QString rootpath{mTDir.path()};
  QList<FsNodeEntry> gNodeEntries;
  const QString fixedJsonName = "SuperMan - Henry Cavill.json";
  const QString fixedJsonBaseName = "SuperMan - Henry Cavill";
  const QString newJsonName = "SuperMan - Chris Evans.json";
  const QString occupiedJsonName = "My Good Boy.json";
  const QString fixedAbsPath{rootpath + '/' + fixedJsonName};
private slots:
  void initTestCase() {
    QVERIFY(mTDir.IsValid());
    gNodeEntries = QList<FsNodeEntry>  //
        {
         FsNodeEntry{"cast_list.txt", false, {}},                                          //
         FsNodeEntry{"My Good Boy.json", false, JsonTestPrecoditionTools::JSON_CONTENTS},  //
         FsNodeEntry{"studio_list.txt", false, {}},                                        //
         FsNodeEntry{"SuperMan - Henry Cavill 1.jpg", false, {}},                          //
         FsNodeEntry{"SuperMan - Henry Cavill 999.mp4", false, "aa"},                      //
         FsNodeEntry{"SuperMan - Henry Cavill.jpg", false, {}},                            //
         FsNodeEntry{"SuperMan - Henry Cavill.json", false, {}},
         };
    mTDir.createEntries(gNodeEntries);
  }

  void init() {
    QFile fixedJsonFile{fixedAbsPath};
    if (fixedJsonFile.size() != 0) {
      fixedJsonFile.resize(0);
    }
    GlobalMockObject::reset();
  }

  void cleanup() { GlobalMockObject::verify(); }

  void HintBaseName_ok() {
    JsonPr jpr;
    QVERIFY(jpr.hintNameWithCast.isEmpty());
    QVERIFY(!jpr.BuildNameHintWithCast()); // unchange
    QVERIFY(jpr.hintNameWithCast.isEmpty());

    jpr.m_Name = "Marvel";
    jpr.m_Cast = SortedUniqStrLst{QStringList{"Chris Evans", "Chris Hemsworth"}};
    QVERIFY(jpr.BuildNameHintWithCast()); // changed
    QCOMPARE(jpr.hintNameWithCast, "Marvel - Chris Evans, Chris Hemsworth");
  }

  void HintForCastStudio_ok() {  //
    JsonPr jpr;
    bool studioChange{true}, castChanged{true};
    jpr.HintForCastStudio("", studioChange, castChanged);
    QCOMPARE(studioChange, false);
    QCOMPARE(castChanged, false);

    auto& psm = StudiosManager::getInst();
    TVendorInfoData tempStudios {
        TNameConverterTbl {
                          {"marvelfilms", "MarvelFilms"},
                          {"marvel films", "MarvelFilms"},
                          {"realmadrid", "ReadMadrid"},
                          {"real madrid", "ReadMadrid"},
                          },
        TNameAllowMononymSet{}
    };
    psm.ProStudioMap().swap(tempStudios);
    OnScopeExit {
      psm.ProStudioMap().swap(tempStudios);
    };
    auto& pm = CastManager::getInst();
    TCastInfoData tempCast{"a1 c1", "b1 d1", "a1 b1"};
    pm.CastSet().swap(tempCast);
    OnScopeExit {
      pm.CastSet().swap(tempCast);
    };

    // Studio(NotInTableStudio) and actor not in table
    {
      QString sentence_bothStudioCastNotInTable{"NotInTableStudio - X1 Y1, X4 Y4"};
      jpr.m_Name = sentence_bothStudioCastNotInTable;
      jpr.m_Studio = "NotInTableStudio";                             // not in ProStudioMap
      jpr.m_Cast = SortedUniqStrLst{QStringList{"X1 Y1", "X4 Y4"}};  // not in CastSet
      studioChange = true;
      castChanged = true;
      jpr.HintForCastStudio(sentence_bothStudioCastNotInTable, studioChange, castChanged);
      QVERIFY(!studioChange);
      QVERIFY(!castChanged);
    }

    // Studio(Marvel Films) and 3 actors(A1 C1, A1 B1, B1 D1) in table
    {
      QString sentence{"A1 C1, G1, A1 B1, B1 D1.mp4"};
      jpr.m_Name = "Marvel Films- Read Madrid - A1 C1, G1, A1 B1";
      jpr.m_Studio = "OtherStudio";
      jpr.m_Cast = SortedUniqStrLst{QStringList{"B1 D1"}};  // casts delta: only a1b1 and a1c1

      studioChange = false;
      castChanged = false;
      jpr.HintForCastStudio(sentence, studioChange, castChanged);
      QCOMPARE(studioChange, true);
      QCOMPARE(castChanged, true);

      QVERIFY(jpr.BuildNameHintWithCast());
      QCOMPARE(jpr.hintNameWithCast, "Marvel Films- Read Madrid - A1 C1, G1, A1 B1 - B1 D1");
      jpr.RejectBaseNameHint();
      QCOMPARE(jpr.hintNameWithCast, "");

      QCOMPARE(jpr.hintCast, "A1 B1,A1 C1");  // hint cast no need sorted
      jpr.RejectCastHint();
      QCOMPARE(jpr.hintCast, "");

      QCOMPARE(jpr.hintStudio, "MarvelFilms");
      jpr.RejectStudioHint();
      QCOMPARE(jpr.hintStudio, "");

      QCOMPARE(jpr.m_Name, "Marvel Films- Read Madrid - A1 C1, G1, A1 B1");  // name not change
      QCOMPARE(jpr.m_Studio, "OtherStudio");                                 // studio not fill automatically
      QCOMPARE(jpr.m_Cast, SortedUniqStrLst{QStringList{"B1 D1"}});          // cast not fill automatically
    }
  }

  void fromJsonFile_ok() {
    // precondition
    const QFile fixedFi{fixedAbsPath};
    QCOMPARE(fixedFi.size(), 0);  // empty at first
    const auto& jPr = JsonPr::fromJsonFile(fixedFi.fileName());
    QCOMPARE(jPr.m_Prepath, rootpath);
    QCOMPARE(jPr.jsonFileName, fixedJsonName);

    // 2. "Name" find, other key need insert by StandardlizeKeyValue ok
    QVERIFY(jPr.m_Name != PathTool::GetBaseName(fixedJsonName));  // should not be replaced automatically
    QCOMPARE(jPr.m_Name, "");
    QVERIFY(jPr.m_Cast.isEmpty());
    QVERIFY(jPr.m_Studio.isEmpty());
    QVERIFY(jPr.m_Tags.isEmpty());
    QVERIFY(jPr.m_Detail.isEmpty());
    QVERIFY(jPr.m_Uploaded.isEmpty());
    QCOMPARE(jPr.m_Rate, 0);
    QCOMPARE(jPr.m_Size, 0);
    QVERIFY(jPr.m_Resolution.isEmpty());
    QVERIFY(jPr.m_Bitrate.isEmpty());
    QVERIFY(jPr.m_Hot.isEmpty());
    QCOMPARE(jPr.m_Duration, 0);
    QVERIFY(jPr.m_ImgName.isEmpty());
    QVERIFY(jPr.m_VidName.isEmpty());

    JsonPr jPr2{fixedFi.fileName()};
    QCOMPARE(jPr, jPr2);

    // default constructor and one path element constructor only differ in jsonFileName
    JsonPr jPr3;
    jPr3.jsonFileName = jPr2.jsonFileName;
    QCOMPARE(jPr3, jPr2);
  }

  void construct_ok() {
    // precondition
    const QFile fixedFi{fixedAbsPath};
    QCOMPARE(fixedFi.size(), 0);

    // procedure
    // 1. load from empty file
    JsonPr jPr{fixedFi.fileName()};
    QCOMPARE(jPr.m_Prepath, rootpath);
    QCOMPARE(jPr.jsonFileName, fixedJsonName);
    QVERIFY(!jPr.bModified);

    // 3. prepare a json that contains deprecated key ProductionStudio, Performers
    using namespace JsonModelField;
    QVariantHash dict;
    dict[ENUM_2_STR(Name)] = "SuperMan - Henry Cavill [2020]";
    dict["ProductionStudio"] = "SuperMan";
    dict[ENUM_2_STR(Performers)] = QStringList{"Henry Cavill", "Chris Evans"};
    dict[ENUM_2_STR(Tags)] = QStringList{"friction", "science"};
    dict[ENUM_2_STR(Detail)] = "Description of SuperMan - Henry Cavill";
    dict[ENUM_2_STR(ImgName)] = QStringList{"A 2.jpg", "A 1.jpg"};
    dict[ENUM_2_STR(VidName)] = "A.mp4";
    QVERIFY(JsonHelper::DumpJsonDict(dict, jPr.GetJsonFileAbsPath()));

    // Reload deprecated should be replaced by m_Studio, m_Cast in cache
    QVERIFY(jPr.Reload());
    QCOMPARE(jPr.m_Name, "SuperMan - Henry Cavill [2020]");
    QCOMPARE(jPr.m_Studio, "SuperMan");
    QCOMPARE(jPr.m_Cast.join(), "Chris Evans,Henry Cavill");
    QCOMPARE(jPr.m_Tags.join(), "friction,science");
    QCOMPARE(jPr.m_Detail, "Description of SuperMan - Henry Cavill");
    QCOMPARE(jPr.m_ImgName, (QStringList{"A 2.jpg", "A 1.jpg"}));
    QCOMPARE(jPr.m_VidName, "A.mp4");

    // 4. Write without deprecated key ProductionStudio, Performers should ok, hint filed should be cleared
    // Tags/Cast/Hot should be sorted and unique before write into json file
    jPr.hintNameWithCast = "SuperMan - Henry Cavill [2020] - Chris Evans,Henry Cavill";
    jPr.hintCast = "Lalala..";
    jPr.hintStudio = "BLA.BLA..";
    QVERIFY(jPr.WriteIntoFiles());
    QVERIFY(jPr.hintNameWithCast.isEmpty());
    QVERIFY(jPr.hintCast.isEmpty());
    QVERIFY(jPr.hintStudio.isEmpty());

    const auto& writedJson = JsonHelper::MovieJsonLoader(jPr.GetJsonFileAbsPath());
    QVERIFY(!writedJson.contains("ProductionStudio"));
    QVERIFY(!writedJson.contains(ENUM_2_STR(Performers)));
    QCOMPARE(writedJson[ENUM_2_STR(Name)], dict[ENUM_2_STR(Name)]);
    QCOMPARE(writedJson[ENUM_2_STR(Studio)], dict["ProductionStudio"]);
    QCOMPARE(writedJson[ENUM_2_STR(Cast)], (QStringList{"Chris Evans", "Henry Cavill"}));  // Cast should sorted
    QCOMPARE(writedJson[ENUM_2_STR(Tags)], (QStringList{"friction", "science"}));          // Tags should also sorted
    QCOMPARE(writedJson[ENUM_2_STR(Detail)], dict[ENUM_2_STR(Detail)]);
    QCOMPARE(writedJson[ENUM_2_STR(ImgName)], dict[ENUM_2_STR(ImgName)]);
    QCOMPARE(writedJson[ENUM_2_STR(VidName)], dict[ENUM_2_STR(VidName)]);
  }

  void Sync_Name_value_by_Json_file_basename_ok() {
    // precondition
    const QFile fixedFi{fixedAbsPath};
    QCOMPARE(fixedFi.size(), 0);
    QCOMPARE(fixedJsonBaseName, PathTool::GetBaseName(fixedJsonName));

    // procedure
    JsonPr jPr{fixedFi.fileName()};
    jPr.m_Name = "Anything else name";
    // Sync first time ok
    QVERIFY(jPr.m_Name != fixedJsonBaseName);
    QVERIFY(jPr.SyncNameValueFromFileBaseName());
    QVERIFY(jPr.m_Name == fixedJsonBaseName);
    // Sync again, skip
    QVERIFY(!jPr.SyncNameValueFromFileBaseName());
    QVERIFY(jPr.m_Name == fixedJsonBaseName);
  }

  void Rename_ok() {
    const QStringList relatedNames{
        // environment exist MUST
        "SuperMan - Henry Cavill.json",    // fixedJsonName
        "SuperMan - Henry Cavill.jpg",     //
        "SuperMan - Henry Cavill 1.jpg",   //
        "SuperMan - Henry Cavill 999.mp4"  //
    };
    const QStringList newRelatedNames{
        // environment not exist MUST
        "SuperMan - Chris Evans.json",    // newJsonName
        "SuperMan - Chris Evans.jpg",     //
        "SuperMan - Chris Evans 1.jpg",   //
        "SuperMan - Chris Evans 999.mp4"  //
    };
    QCOMPARE(relatedNames.size(), newRelatedNames.size());

    // precondition
    QDir dir{rootpath};
    for (const QString& name : relatedNames) {
      QVERIFY2(dir.exists(name), qPrintable(name));
    }
    const QFile fixedFi{fixedAbsPath};
    QCOMPARE(fixedFi.size(), 0);

    // procedure
    // 1. load from empty file
    JsonPr jPr{fixedFi.fileName()};
    QCOMPARE(jPr.m_Prepath, rootpath);
    QCOMPARE(jPr.jsonFileName, fixedJsonName);
  }

  void Construct_Clear_CastStudioValue_ok() {
    auto& pm = CastManager::getInst();
    auto& psm = StudiosManager::getInst();
    TCastInfoData tempCastsList{"chris hemsworth", "keanu reeves", "chris evans"};
    TVendorInfoData tempStudiosMap{
        TNameConverterTbl{
                          {"paramount pictures", "Paramount Pictures"},
                          },
        TNameAllowMononymSet{}
    };
    pm.CastSet().swap(tempCastsList);
    psm.ProStudioMap().swap(tempStudiosMap);
    OnScopeExit {
      pm.CastSet().swap(tempCastsList);
      psm.ProStudioMap().swap(tempStudiosMap);
    };

    JsonPr jr{""};
    // 1. Name Fields value is empty, skip
    QVERIFY(jr.m_Name.isEmpty());
    QVERIFY(!jr.ConstructCastStudioValue());
    // 2.0 when inited studio/cast are empty, return false
    jr.m_Name = "Marvil Films X Men HughX JackmanX, MichaelX FassbenderX";
    QCOMPARE(pm.CastSet().contains(QString("HughX JackmanX").toLower()), false);
    QCOMPARE(pm.CastSet().contains(QString("MichaelX FassbenderX").toLower()), false);
    // 2.1 should no change
    QVERIFY(!jr.ConstructCastStudioValue());
    QCOMPARE(jr.m_Studio.isEmpty(), true);
    QCOMPARE(jr.m_Cast.isEmpty(), true);

    const QString& expectName{"Paramount Pictures - Thunder - Keanu Reeves, Chris Hemsworth, Chris Evans"};
    const QString& expectStudio{"Paramount Pictures"};
    const QStringList& expectCast{"Chris Evans", "Chris Hemsworth", "Keanu Reeves"};

    jr.m_Name = expectName;
    // construct first time, change
    QVERIFY(jr.ConstructCastStudioValue());
    QCOMPARE(jr.m_Studio, expectStudio);
    QCOMPARE(jr.m_Cast.toSortedList(), expectCast);
    // construct again, no change
    QVERIFY(!jr.ConstructCastStudioValue());
    QCOMPARE(jr.m_Studio, expectStudio);
    QCOMPARE(jr.m_Cast.toSortedList(), expectCast);

    // clear first time, change
    QVERIFY(!jr.m_Cast.isEmpty());
    QVERIFY(!jr.m_Studio.isEmpty());
    QVERIFY(jr.ClearCastStudioValue());
    QVERIFY(jr.m_Cast.isEmpty());
    QVERIFY(jr.m_Studio.isEmpty());
    // clear again, no change
    QVERIFY(!jr.ClearCastStudioValue());
    QVERIFY(jr.m_Cast.isEmpty());
    QVERIFY(jr.m_Studio.isEmpty());
  }

  void SetStudio_ok() {
    JsonPr jr{""};
    // set new name first time, change
    QString newStudioName = "New XXX Studio";
    QVERIFY(jr.m_Name != newStudioName);
    QVERIFY(jr.SetStudio(newStudioName));
    QCOMPARE(jr.m_Studio, newStudioName);
    // set same name again, no change
    QVERIFY(!jr.SetStudio(newStudioName));
    QCOMPARE(jr.m_Studio, newStudioName);
  }

  void SetCastOrTags_ok() {
    JsonPr jrDefaultConstuct;
    QCOMPARE(jrDefaultConstuct.m_Name, "");
    QCOMPARE(jrDefaultConstuct.jsonFileName, "");

    JsonPr jr{""};
    QVERIFY(!jr.SetCastOrTags("", JsonModelField::FIELD_OP_TYPE::BUTT, JsonModelField::FIELD_OP_MODE::BUTT));
    QVERIFY(!jr.SetCastOrTags("", JsonModelField::FIELD_OP_TYPE::BUTT, JsonModelField::FIELD_OP_MODE::SET));
    QVERIFY(!jr.SetCastOrTags("", JsonModelField::FIELD_OP_TYPE::BUTT, JsonModelField::FIELD_OP_MODE::APPEND));
    QVERIFY(!jr.SetCastOrTags("", JsonModelField::FIELD_OP_TYPE::BUTT, JsonModelField::FIELD_OP_MODE::REMOVE));
    QVERIFY(!jr.SetCastOrTags("", JsonModelField::FIELD_OP_TYPE::CAST, JsonModelField::FIELD_OP_MODE::BUTT));
    QVERIFY(!jr.SetCastOrTags("", JsonModelField::FIELD_OP_TYPE::TAGS, JsonModelField::FIELD_OP_MODE::BUTT));

    // --------------------------- Cast
    jr.m_Cast.setBatch(QStringList{"C", "D"});
    QCOMPARE(jr.m_Cast.join(), "C,D");

    // set first time, change
    QVERIFY(jr.SetCastOrTags("A,B", JsonModelField::FIELD_OP_TYPE::CAST, JsonModelField::FIELD_OP_MODE::SET));
    QCOMPARE(jr.m_Cast.join(), "A,B");
    // set again, no change
    QVERIFY(jr.SetCastOrTags("A,B", JsonModelField::FIELD_OP_TYPE::CAST, JsonModelField::FIELD_OP_MODE::SET));
    QCOMPARE(jr.m_Cast.join(), "A,B");

    // append first time, change
    QVERIFY(jr.SetCastOrTags("C,D", JsonModelField::FIELD_OP_TYPE::CAST, JsonModelField::FIELD_OP_MODE::APPEND));
    QCOMPARE(jr.m_Cast.join(), "A,B,C,D");
    // append again, no change
    QVERIFY(jr.SetCastOrTags("C,D", JsonModelField::FIELD_OP_TYPE::CAST, JsonModelField::FIELD_OP_MODE::APPEND));
    QCOMPARE(jr.m_Cast.join(), "A,B,C,D");

    // remove first time, change
    QVERIFY(jr.SetCastOrTags("C", JsonModelField::FIELD_OP_TYPE::CAST, JsonModelField::FIELD_OP_MODE::REMOVE));
    QCOMPARE(jr.m_Cast.join(), "A,B,D");
    // remove again, no change
    QVERIFY(jr.SetCastOrTags("C", JsonModelField::FIELD_OP_TYPE::CAST, JsonModelField::FIELD_OP_MODE::REMOVE));
    QCOMPARE(jr.m_Cast.join(), "A,B,D");

    // set an empty sentence should empty all
    QVERIFY(jr.SetCastOrTags("", JsonModelField::FIELD_OP_TYPE::CAST, JsonModelField::FIELD_OP_MODE::SET));
    QVERIFY(jr.m_Cast.isEmpty());

    // --------------------------- Tags
    jr.m_Tags.setBatch(QStringList{"C", "D"});
    QCOMPARE(jr.m_Tags.join(), "C,D");

    // set first time, change
    QVERIFY(jr.SetCastOrTags("A,B", JsonModelField::FIELD_OP_TYPE::TAGS, JsonModelField::FIELD_OP_MODE::SET));
    QCOMPARE(jr.m_Tags.join(), "A,B");
    // set again, no change
    QVERIFY(jr.SetCastOrTags("A,B", JsonModelField::FIELD_OP_TYPE::TAGS, JsonModelField::FIELD_OP_MODE::SET));
    QCOMPARE(jr.m_Tags.join(), "A,B");

    // append first time, change
    QVERIFY(jr.SetCastOrTags("C,D", JsonModelField::FIELD_OP_TYPE::TAGS, JsonModelField::FIELD_OP_MODE::APPEND));
    QCOMPARE(jr.m_Tags.join(), "A,B,C,D");
    // append again, no change
    QVERIFY(jr.SetCastOrTags("C,D", JsonModelField::FIELD_OP_TYPE::TAGS, JsonModelField::FIELD_OP_MODE::APPEND));
    QCOMPARE(jr.m_Tags.join(), "A,B,C,D");

    // remove first time, change
    QVERIFY(jr.SetCastOrTags("C", JsonModelField::FIELD_OP_TYPE::TAGS, JsonModelField::FIELD_OP_MODE::REMOVE));
    QCOMPARE(jr.m_Tags.join(), "A,B,D");
    // remove again, no change
    QVERIFY(jr.SetCastOrTags("C", JsonModelField::FIELD_OP_TYPE::TAGS, JsonModelField::FIELD_OP_MODE::REMOVE));
    QCOMPARE(jr.m_Tags.join(), "A,B,D");

    // set an empty sentence should empty all
    QVERIFY(jr.SetCastOrTags("", JsonModelField::FIELD_OP_TYPE::TAGS, JsonModelField::FIELD_OP_MODE::SET));
    QVERIFY(jr.m_Tags.isEmpty());
  }

  void UpdateDurationField_ok() {
    JsonPr jpr;
    QCOMPARE(jpr.FindVideoAbsPath(), "");
    QCOMPARE(jpr.UpdateVideoSizeField(""), false);
    QCOMPARE(jpr.UpdateDurationField(""), false);
    QCOMPARE(jpr.UpdateVideoMD5Field(""), false);

    MOCKER((UserInteractiveMock::FILE_EXIST_TYPE)QFile::exists).expects(exactly(6)).will(returnValue(true));
    MOCKER(FileTool::GetFileSize).expects(exactly(2)).will(returnValue((qint64)1024)); // 1kB
    MOCKER(VideoDurationGetter::GetLengthQuickStatic).expects(exactly(2)).will(returnValue(60 * 1000)); // 60s
    MOCKER(MD5Calculator::GetFileMD5).expects(exactly(2)).will(returnValue(QByteArray{"AAAAAAAABBBBBBBBCCCCCCCCDDDDDDDD"}));

    QString existVideoPathMocked{"AnExistVideo.mp4"};
    QCOMPARE(jpr.m_Size, 0);
    QCOMPARE(jpr.UpdateVideoSizeField(existVideoPathMocked), true); // 1st FileTool::GetFileSize
    QVERIFY(jpr.m_Size > 0);
    QCOMPARE(jpr.UpdateVideoSizeField(existVideoPathMocked), false); // 2st FileTool::GetFileSize unchange

    QCOMPARE(jpr.m_Duration, 0);
    QCOMPARE(jpr.UpdateDurationField(existVideoPathMocked), true); // 1st GetLengthQuickStatic
    QCOMPARE(jpr.m_Duration, 60 * 1000);
    QCOMPARE(jpr.UpdateDurationField(existVideoPathMocked), false); // 2nd GetLengthQuickStatic unchange

    QCOMPARE(jpr.m_MD5, QString());
    QCOMPARE(jpr.UpdateVideoMD5Field(existVideoPathMocked), true); // 1st GetFileMD5
    QCOMPARE(jpr.m_MD5, QString("AAAAAAAABBBBBBBBCCCCCCCCDDDDDDDD"));
    QCOMPARE(jpr.UpdateVideoMD5Field(existVideoPathMocked), false); // 2st GetFileMD5 unchange
  }

  void FindVideoAbsPath_ok() {
    MOCKER(MD5Calculator::GetFileMD5).expects(exactly(1)).will(returnValue(QByteArray{"AAAAAAAABBBBBBBBCCCCCCCCDDDDDDDD"}));
    MOCKER(VideoDurationGetter::GetLengthQuickStatic).expects(exactly(1)).will(returnValue(60 * 1000));

    JsonPr jpr{"any random file.json"};  // no video at all
    QCOMPARE(jpr.FindVideoAbsPath(), "");
    QCOMPARE(jpr.UpdateVideoSizeField(), false);
    QCOMPARE(jpr.UpdateDurationField(), false);
    QCOMPARE(jpr.UpdateVideoMD5Field(), false);

    QString videoContainsMP4 = mTDir.itemPath("SuperMan - Henry Cavill 999.mp4");
    QString notExistJsonPath = mTDir.itemPath("SuperMan - Henry Cavill 999.json");
    JsonPr jpr2{notExistJsonPath};  // no video at all
    QCOMPARE(jpr2.FindVideoAbsPath(), videoContainsMP4);

    QCOMPARE(jpr2.m_Size, 0);
    QCOMPARE(jpr2.UpdateVideoSizeField(), true);
    QCOMPARE(jpr2.m_Size, QFile(videoContainsMP4).size());

    QCOMPARE(jpr2.m_Duration, 0);
    QCOMPARE(jpr2.UpdateDurationField(), true);
    QCOMPARE(jpr2.m_Duration, 60 * 1000);

    QCOMPARE(jpr2.m_MD5, QString());
    QCOMPARE(jpr2.UpdateVideoMD5Field(), true);
    QCOMPARE(jpr2.m_MD5, QString("AAAAAAAABBBBBBBBCCCCCCCCDDDDDDDD"));
  }
};

#include "JsonPrTest.moc"
REGISTER_TEST(JsonPrTest, false)
