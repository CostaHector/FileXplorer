#include <QtTest/QtTest>
#include "PlainTestSuite.h"
// add necessary includes here

#include "NameStandardizer.h"
#include "StudiosManager.h"

class NameStandardizerTest : public PlainTestSuite {
  Q_OBJECT
public:
private slots:
  void init() { //
    StudiosManager::getInst().clear();
  }

  // 1) 字符级替换（非断行空格 / 非法字符 / 引号）
  void remove_nbspInHtml_ok() {
    QCOMPARE(NameStandardizer::StdFileName("A B"), "A B");
    QCOMPARE(NameStandardizer::StdFileName("A&amp;B"), "A&B");
    QCOMPARE(NameStandardizer::StdFileName("A—B"), "A - B");
    QCOMPARE(NameStandardizer::StdFileName("A B…"), "A B");

    QCOMPARE(NameStandardizer::StdFileName("A#’“”\"/:*?<>|B"), "A '''' B");
  }

  // 2) 空白+标点标准化； 连续空白
  void spaceBeforePunctuate_ok() {
    QCOMPARE(NameStandardizer::StdFileName("A , B"), "A, B");
    QCOMPARE(NameStandardizer::StdFileName("A ,B"), "A, B");

    QCOMPARE(NameStandardizer::StdFileName("A ! B"), "A! B");
    QCOMPARE(NameStandardizer::StdFileName("A !B"), "A! B");

    QCOMPARE(NameStandardizer::StdFileName("A B"), "A B");
    QCOMPARE(NameStandardizer::StdFileName("A       B"), "A B");
  }

  // 3) 去种子前缀
  void removeFixedLeadingString_ok() {
    QCOMPARE(NameStandardizer::StdFileName("[GT]A"), "A");
    QCOMPARE(NameStandardizer::StdFileName("[FL] A"), "A");
    QCOMPARE(NameStandardizer::StdFileName("[FFL] A"), "A");
    QCOMPARE(NameStandardizer::StdFileName("[FFL] [MMM] Movie Name"), "MMM - Movie Name");
    QCOMPARE(NameStandardizer::StdFileName("[FFL][MMM] Movie Name"), "MMM - Movie Name");
  }

  // 所有括号 "-"
  void removeBraceBacketCurlyBrace_ok() {
    QCOMPARE(NameStandardizer::StdFileName("[A] B"), "A - B");

    // leading open brackets {[( delete;
    QCOMPARE(NameStandardizer::StdFileName("C [A]"), "C - A");
    QCOMPARE(NameStandardizer::StdFileName("C (A)"), "C - A");
    QCOMPARE(NameStandardizer::StdFileName("C {A}"), "C - A");

    // close bracket to " - ";
    QCOMPARE(NameStandardizer::StdFileName("C [A]E"), "C - A - E");
    QCOMPARE(NameStandardizer::StdFileName("C [A)E"), "C - A - E");
    QCOMPARE(NameStandardizer::StdFileName("C [A}E"), "C - A - E");
  }

  // 空白连字符空白 "-"
  // 连续连字符 "-"
  void spaceHypenSpace_continuousHypen_ok() {
    QCOMPARE(NameStandardizer::StdFileName("A - -   C"), "A - C");
    QCOMPARE(NameStandardizer::StdFileName("A- - -C"), "A - C");

    QCOMPARE(NameStandardizer::StdFileName("A---C"), "A - C");
  }

  // 连字符句号/空格句号 只保留句号
  void hypenDot_spaceDot_ok() {
    QCOMPARE(NameStandardizer::StdFileName("A .mp4"), "A.mp4");
    QCOMPARE(NameStandardizer::StdFileName("A-.mp4"), "A.mp4");
  }

  // 5) 替换 还原 展开连字符为 FILENAME_STD_SEPERATOR 作为可视化分隔符
  void spaceBeforeOrAfterHypen_ok() {
    QCOMPARE(NameStandardizer::StdFileName("A - B"), "A - B");
    QCOMPARE(NameStandardizer::StdFileName("A  - B"), "A - B");
    QCOMPARE(NameStandardizer::StdFileName("A -  B"), "A - B");
  }

  // 6) trim
  void leading_trailing_space() {
    QCOMPARE(NameStandardizer::StdFileName("      A"), "A");
    QCOMPARE(NameStandardizer::StdFileName("A      "), "A");
    QCOMPARE(NameStandardizer::StdFileName("      A           "), "A");
  }

  void basicFunc_ok() {
    TVendorInfoData data {
        TNameConverterTbl//
        {
         {"marvelfilms", "MarvelFilms"},
         {"marvel films", "MarvelFilms"},
         {"realmadrid", "ReadMadrid"},
         {"real madrid", "ReadMadrid"},
         }, //
        TNameAllowMononymSet{}
    };

    static auto& psm = StudiosManager::getInst();
    psm.ProStudioMap().swap(data);

    QCOMPARE(NameStandardizer::StdFileName("marvelfilms-1.mp4"), "MarvelFilms - 1.mp4");
    QCOMPARE(NameStandardizer::StdFileName("marvel films-1.mp4"), "MarvelFilms - 1.mp4");
    QCOMPARE(NameStandardizer::StdFileName("[marvel films]1.mp4"), "MarvelFilms - 1.mp4");
    QCOMPARE(NameStandardizer::StdFileName("[marvel films-]-1.mp4"), "MarvelFilms - 1.mp4");
    QCOMPARE(NameStandardizer::StdFileName("(marvel films)-1.mp4"), "MarvelFilms - 1.mp4");
    QCOMPARE(NameStandardizer::StdFileName("(marvel films) 1.mp4"), "MarvelFilms - 1.mp4");
    QCOMPARE(NameStandardizer::StdFileName("real madrid - 1.mp4"), "ReadMadrid - 1.mp4");
    QCOMPARE(NameStandardizer::StdFileName("[real madrid]1.mp4"), "ReadMadrid - 1.mp4");

    QCOMPARE(NameStandardizer::StdFileName("euro cup - real madrid 2016 DVD.mp4"), "euro cup - ReadMadrid 2016 DVD.mp4");
  }
};


#include "NameStandardizerTest.moc"
REGISTER_TEST(NameStandardizerTest, false)
