#include <QtTest/QtTest>
#include "PlainTestSuite.h"

#include "BeginToExposePrivateMember.h"
#include "RenameWidget_CastElider.h"
#include "EndToExposePrivateMember.h"

#include "Configuration.h"
#include "RenamerKey.h"
#include "NameTool.h"

class RenameWidget_CastEliderTest : public PlainTestSuite {
  Q_OBJECT
public:
private slots:
  void cleanupTestCase() {
    Configuration().clear();
  }

  void init() {
    Configuration().clear();
  }

  void init_ok() {
    {
      RenameWidget_CastElider ce;
      ce.init();
      QCOMPARE(ce.m_fullpathLengthEndValue, RenamerKey::FULL_PATH_END_LENGTH.v.data.i);

      QVERIFY(ce.m_recursiveCB != nullptr);
      QVERIFY(!ce.m_recursiveCB->isEnabled());
      QVERIFY(!ce.m_recursiveCB->isChecked());

      // fixed: independent.
      QVERIFY(ce.m_nameSeparateExtCB != nullptr);
      QVERIFY(!ce.m_nameSeparateExtCB->isEnabled());
      QVERIFY(ce.m_nameSeparateExtCB->isChecked());

      QVERIFY(ce.m_fullpathEndLengthLE != nullptr);
      QCOMPARE(ce.m_fullpathEndLengthLE->text(), QString::number(RenamerKey::FULL_PATH_END_LENGTH.v.data.i));

      // out of range will not crash
      QCOMPARE(ce.preAt(-1), "");
      QCOMPARE(ce.fileNameAt(-1), "");
      QCOMPARE(ce.relativePathAt(-1), "");

      QCOMPARE(ce.preAt(1), "");
      QCOMPARE(ce.fileNameAt(1), "");
      QCOMPARE(ce.relativePathAt(1), "");

      ce.m_fullpathEndLengthLE->setText("999999999");
      QVERIFY(!ce.onFullPathEndLengthChanged("999999999"));

      ce.m_fullpathEndLengthLE->setText("notANumber");
      QVERIFY(!ce.onFullPathEndLengthChanged("notANumber"));

      ce.m_fullpathEndLengthLE->setText("201");
      QVERIFY(ce.onFullPathEndLengthChanged("201")); // changed valid
      QCOMPARE(ce.m_fullpathLengthEndValue, 201);

      QVERIFY(!ce.onFullPathEndLengthChanged("201")); // unchange
    }
    // save in destructor
    QCOMPARE(getConfig(RenamerKey::FULL_PATH_END_LENGTH).toInt(), 201);
  }


  void onFullPathEndLengthChanged_not_out_of_system_max_path_length() {
    static_assert(sizeof("C:/home/"
                         ".json") - 1 == 8 + 5, "");
    static_assert(sizeof("C:/home/"
                         "_tn.jpg") - 1 == 8 + 7, "");
    // "C:/home/" = 3+4+1=8
    // ".json" = 5
    // "_tn.jpg" = 7
    // 留给json的字符数 < m_fullpathLengthEndValue - 8-5
    // 留给jpg的字符数  < m_fullpathLengthEndValue - 8-7
    constexpr int MAX_LENGTH_END = 8 + 14 + 5; // 中间部分可以放<14字符

    setConfig(RenamerKey::FULL_PATH_END_LENGTH, MAX_LENGTH_END);
    const QString currentPath{"C:"};
    QStringList relNames
        {
        // change
        "home/a.json",
        "home/a_tn.jpg",
        "home/b_t.json"
        };
    QMap<QString, QString> relatedFile2Json
        {
         {"home/a.json", "home/a.json"},
         {"home/a_tn.jpg", "home/a.json"},
         {"home/b_t.json", "home/b_t.json"},
         };
    QMap<QString, QStringList> relativeJson2Cast
        {
         {"home/a.json", QStringList{"0123", "456789"}},
         {"home/b_t.json", QStringList{"3210", "987654"}},
         };

    RenameWidget_CastElider ce;
    ce.init();
    ce.initCoreName2CastListMap(relativeJson2Cast);
    ce.initRelatedFile2Json(relatedFile2Json);
    ce.InitTextEditContent(currentPath, relNames);

    QCOMPARE(ce.pathBeforeItemCharsCountAt(0), sizeof("C:/home/") - 1);
    QCOMPARE(ce.pathBeforeItemCharsCountAt(1), sizeof("C:/home/") - 1);
    QCOMPARE(ce.pathBeforeItemCharsCountAt(2), sizeof("C:/home/") - 1);

    // lengthMaxEnd边界不可取到
    static_assert(sizeof("a - "
                         "0123"
                         ", etc") == 14, "Chars count must equal 4+4+5+1");
    QCOMPARE(NameTool::ComposeNameWithinLimit("a", QStringList{"0123", "456789"}, 13), "a");
    QCOMPARE(NameTool::ComposeNameWithinLimit("a", QStringList{"0123", "456789"}, 14), "a - 0123, etc");
    QCOMPARE(NameTool::ComposeNameWithinLimit("a", QStringList{"0123", "456789"}, 15), "a - 0123, etc");
    QCOMPARE(NameTool::ComposeNameWithinLimit("a", QStringList{"0123", "456789"}, 16), "a - 0123, etc");
    static_assert(sizeof("a - "
                         "0123"
                         ", "
                         "456789") == 17, "Chars count must equal 4+4+2+6+1");
    QCOMPARE(NameTool::ComposeNameWithinLimit("a", QStringList{"0123", "456789"}, 17), "a - 0123, 456789");
    {
      QCOMPARE(ce.preAt(0), "/home/");
      QCOMPARE(ce.preAt(1), "/home/");
      QCOMPARE(ce.preAt(2), "/home/");
      QCOMPARE(ce.fileNameAt(0), "a.json");
      QCOMPARE(ce.fileNameAt(1), "a_tn.jpg");
      QCOMPARE(ce.fileNameAt(2), "b_t.json");
      QCOMPARE(ce.relativePathAt(0), "/home/a.json");
      QCOMPARE(ce.relativePathAt(1), "/home/a_tn.jpg");
      QCOMPARE(ce.relativePathAt(2), "/home/b_t.json");
    }

    // init value ok
    QCOMPARE(ce.m_nExtTE->toPlainText(), ".json\n"
                                         ".jpg\n"
                                         ".json");
    // 8 + 14 + 5 对于.json中间可用<14
    // 8 + 12 + 7 对于_tn.jpg中间可用<12
    QCOMPARE(ce.m_fullpathEndLengthLE->text(), "27");
    QCOMPARE(ce.m_nBaseTE->toPlainText(),
             "a - 0123, etc\n"
             "a - 0123, etc_tn\n" // 新名必须在一个组内， 不可由于缩写导致SceneMixed错组
             "b_t");
    ce.m_fullpathEndLengthLE->setText("29");
    QVERIFY(ce.onFullPathEndLengthChanged("29"));
    QCOMPARE(ce.m_nBaseTE->toPlainText(),
             "a - 0123, etc\n"
             "a - 0123, etc_tn\n"
             "b_t - 3210, etc");
  }

  void initial_default_ok() {
    const QString currentPath{"/home/random_path"};
    QStringList relNames
        {
         // change {Chris Hemsworth, Natalie Portman}
         "pre/underpre/Marvel Studios - Thor.json",
         "pre/underpre/Marvel Studios - Thor_tn.jpg",
         // change {Chris Evans, Sebastian Stan}
         "pre/Marvel Studios - Captain America The First Avenger.json",
         "pre/Marvel Studios - Captain America The First Avenger 0.jpg",
         "pre/Marvel Studios - Captain America The First Avenger 1.png",
         "pre/Marvel Studios - Captain America The First Avenger.mp4",
         // change {Gwyneth Paltrow, Robert Downey Jr}
         "Marvel Studios - Iron Man.json",
         "Marvel Studios - Iron Man 0.jpg",
         "Marvel Studios - Iron Man 1.png",
         "Marvel Studios - Iron Man.mp4",
         // unchange {Robert Downey Jr, Chris Hemsworth, Chris Evans}
         "Marvel Studios - Avengers Infinity War (2018) - Robert Downey Jr, Chris Hemsworth, Chris Evans.json",
         };
    QMap<QString, QString> relatedFile2Json
        {
        {"pre/underpre/Marvel Studios - Thor.json", "pre/underpre/Marvel Studios - Thor.json"},
        {"pre/underpre/Marvel Studios - Thor_tn.jpg", "pre/underpre/Marvel Studios - Thor.json"},
        //
        {"pre/Marvel Studios - Captain America The First Avenger.json", "pre/Marvel Studios - Captain America The First Avenger.json"},
        {"pre/Marvel Studios - Captain America The First Avenger 0.jpg", "pre/Marvel Studios - Captain America The First Avenger.json"},
        {"pre/Marvel Studios - Captain America The First Avenger 1.png", "pre/Marvel Studios - Captain America The First Avenger.json"},
        {"pre/Marvel Studios - Captain America The First Avenger.mp4", "pre/Marvel Studios - Captain America The First Avenger.json"},
        //
        {"Marvel Studios - Iron Man.json", "Marvel Studios - Iron Man.json"},
        {"Marvel Studios - Iron Man 0.jpg", "Marvel Studios - Iron Man.json"},
        {"Marvel Studios - Iron Man 1.png", "Marvel Studios - Iron Man.json"},
        {"Marvel Studios - Iron Man.mp4", "Marvel Studios - Iron Man.json"},
        //
        {"Marvel Studios - Avengers Infinity War (2018) - Robert Downey Jr, Chris Hemsworth, Chris Evans.json", "Marvel Studios - Avengers Infinity War (2018) - Robert Downey Jr, Chris Hemsworth, Chris Evans.json"}
        };
    QMap<QString, QStringList> relativeJson2Cast
        {
         {"pre/underpre/Marvel Studios - Thor.json", QStringList{"Chris Hemsworth", "Natalie Portman"}},
         {"pre/Marvel Studios - Captain America The First Avenger.json", QStringList{"Chris Evans", "Sebastian Stan"}},
         {"Marvel Studios - Iron Man.json", QStringList{"Gwyneth Paltrow", "Robert Downey Jr"}},
         {"Marvel Studios - Avengers Infinity War (2018) - Robert Downey Jr, Chris Hemsworth, Chris Evans.json", QStringList{"Robert Downey Jr", "Chris Hemsworth", "Chris Evans"}},
         };

    // precondition. m_fullpathLengthEndValue long enough for all cast
    QVERIFY(sizeof("Marvel Studios - Avengers Infinity War (2018) - Robert Downey Jr, Chris Hemsworth, Chris Evans") < 200);
    QVERIFY(RenamerKey::FULL_PATH_END_LENGTH.v.data.i > 200);

    RenameWidget_CastElider ce;
    ce.init();
    ce.initCoreName2CastListMap(relativeJson2Cast);
    ce.initRelatedFile2Json(relatedFile2Json);
    ce.InitTextEditContent(currentPath, relNames);

    // batch count: 2 4 4 1
    // preAt ok
    {
      QCOMPARE(ce.preAt(0), "/pre/underpre/");
      QCOMPARE(ce.preAt(1), "/pre/underpre/");

      QCOMPARE(ce.preAt(2), "/pre/");
      QCOMPARE(ce.preAt(3), "/pre/");
      QCOMPARE(ce.preAt(4), "/pre/");
      QCOMPARE(ce.preAt(5), "/pre/");

      QCOMPARE(ce.preAt(6), "/");
      QCOMPARE(ce.preAt(7), "/");
      QCOMPARE(ce.preAt(8), "/");
      QCOMPARE(ce.preAt(9), "/");

      QCOMPARE(ce.preAt(10), "/");
    }
    // fileNameAt ok
    {
      QCOMPARE(ce.fileNameAt(0), "Marvel Studios - Thor.json");
      QCOMPARE(ce.fileNameAt(1), "Marvel Studios - Thor_tn.jpg");

      QCOMPARE(ce.fileNameAt(2), "Marvel Studios - Captain America The First Avenger.json");
      QCOMPARE(ce.fileNameAt(3), "Marvel Studios - Captain America The First Avenger 0.jpg");
      QCOMPARE(ce.fileNameAt(4), "Marvel Studios - Captain America The First Avenger 1.png");
      QCOMPARE(ce.fileNameAt(5), "Marvel Studios - Captain America The First Avenger.mp4");

      QCOMPARE(ce.fileNameAt(6), "Marvel Studios - Iron Man.json");
      QCOMPARE(ce.fileNameAt(7), "Marvel Studios - Iron Man 0.jpg");
      QCOMPARE(ce.fileNameAt(8), "Marvel Studios - Iron Man 1.png");
      QCOMPARE(ce.fileNameAt(9), "Marvel Studios - Iron Man.mp4");

      QCOMPARE(ce.fileNameAt(10), "Marvel Studios - Avengers Infinity War (2018) - Robert Downey Jr, Chris Hemsworth, Chris Evans.json");
    }
    // relativePathAt ok
    {
      QCOMPARE(ce.relativePathAt(0), "/pre/underpre/Marvel Studios - Thor.json");
      QCOMPARE(ce.relativePathAt(1), "/pre/underpre/Marvel Studios - Thor_tn.jpg");

      QCOMPARE(ce.relativePathAt(2), "/pre/Marvel Studios - Captain America The First Avenger.json");
      QCOMPARE(ce.relativePathAt(3), "/pre/Marvel Studios - Captain America The First Avenger 0.jpg");
      QCOMPARE(ce.relativePathAt(4), "/pre/Marvel Studios - Captain America The First Avenger 1.png");
      QCOMPARE(ce.relativePathAt(5), "/pre/Marvel Studios - Captain America The First Avenger.mp4");

      QCOMPARE(ce.relativePathAt(6), "/Marvel Studios - Iron Man.json");
      QCOMPARE(ce.relativePathAt(7), "/Marvel Studios - Iron Man 0.jpg");
      QCOMPARE(ce.relativePathAt(8), "/Marvel Studios - Iron Man 1.png");
      QCOMPARE(ce.relativePathAt(9), "/Marvel Studios - Iron Man.mp4");

      QCOMPARE(ce.relativePathAt(10),"/Marvel Studios - Avengers Infinity War (2018) - Robert Downey Jr, Chris Hemsworth, Chris Evans.json");
    }

    // init value ok
    const QString& sNewName = ce.m_nBaseTE->toPlainText();
    const QString& sNewExt = ce.m_nExtTE->toPlainText();
    QCOMPARE(sNewExt,
             ".json\n.jpg\n"
             ".json\n.jpg\n.png\n.mp4\n"
             ".json\n.jpg\n.png\n.mp4\n"
             ".json");
    QCOMPARE(sNewName,
             "Marvel Studios - Thor - Chris Hemsworth, Natalie Portman\n"
             "Marvel Studios - Thor - Chris Hemsworth, Natalie Portman_tn\n"
             "Marvel Studios - Captain America The First Avenger - Chris Evans, Sebastian Stan\n"
             "Marvel Studios - Captain America The First Avenger - Chris Evans, Sebastian Stan 0\n"
             "Marvel Studios - Captain America The First Avenger - Chris Evans, Sebastian Stan 1\n"
             "Marvel Studios - Captain America The First Avenger - Chris Evans, Sebastian Stan\n"
             "Marvel Studios - Iron Man - Gwyneth Paltrow, Robert Downey Jr\n"
             "Marvel Studios - Iron Man - Gwyneth Paltrow, Robert Downey Jr 0\n"
             "Marvel Studios - Iron Man - Gwyneth Paltrow, Robert Downey Jr 1\n"
             "Marvel Studios - Iron Man - Gwyneth Paltrow, Robert Downey Jr\n"
             "Marvel Studios - Avengers Infinity War (2018) - Robert Downey Jr, Chris Hemsworth, Chris Evans");
  }
};

#include "RenameWidget_CastEliderTest.moc"
REGISTER_TEST(RenameWidget_CastEliderTest, false)
