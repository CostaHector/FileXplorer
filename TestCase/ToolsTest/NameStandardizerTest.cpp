#include <QtTest/QtTest>
#include "PlainTestSuite.h"
// add necessary includes here

#include "NameStandardizer.h"
#include "StudiosManager.h"

class NameStandardizerTest : public PlainTestSuite {
  Q_OBJECT
public:
  NameStandardizer ns;
private slots:
  void init() { //
    StudiosManager::getInst().clear();
  }

  void test_remove_nbspInHtml() {
    QCOMPARE(ns("A B"), "A B");
  }
  void test_removeSpecialChar() {
    QCOMPARE(ns("A#’“”\"/:*?<>|B"), "A '''' B");
  }
  void test_RemoveContinuousSpace() {
    QCOMPARE(ns("A B"), "A B");
    QCOMPARE(ns("A       B"), "A B");
  }
  void test_RemoveLeadingAndTrailingSpace() {
    QCOMPARE(ns("      A"), "A");
    QCOMPARE(ns("A      "), "A");
    QCOMPARE(ns("      A           "), "A");
  }
  void test_RemoveSpaceBeforeDot() {
    QCOMPARE(ns("A .mp4"), "A.mp4");
  }
  void test_SpaceBeforeOrAfterComma();
  void test_SpaceBeforeOrAfterExclamationMark();
  void test_SpaceBeforeOrAfterHypen();
  void test_RemoveFixedLeading() {
    QCOMPARE(ns("[GT]A"), "A");
    QCOMPARE(ns("[FL] A"), "A");
    QCOMPARE(ns("[FFL] A"), "A");
    QCOMPARE(ns("[A"), "A");
    QCOMPARE(ns("[FFL] [MMM] Movie Name"), "MMM - Movie Name");
    QCOMPARE(ns("[FFL][MMM] Movie Name"), "MMM - Movie Name");
  }
  void test_RemoveMultiHypen();
  void test_RemoveBacket();

  void test_BasicFunc() {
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

    QCOMPARE(ns("marvelfilms-1.mp4"), "MarvelFilms - 1.mp4");
    QCOMPARE(ns("marvel films-1.mp4"), "MarvelFilms - 1.mp4");
    QCOMPARE(ns("[marvel films]1.mp4"), "MarvelFilms - 1.mp4");
    QCOMPARE(ns("[marvel films-]-1.mp4"), "MarvelFilms - 1.mp4");
    QCOMPARE(ns("(marvel films)-1.mp4"), "MarvelFilms - 1.mp4");
    QCOMPARE(ns("(marvel films) 1.mp4"), "MarvelFilms - 1.mp4");
    QCOMPARE(ns("real madrid - 1.mp4"), "ReadMadrid - 1.mp4");
    QCOMPARE(ns("[real madrid]1.mp4"), "ReadMadrid - 1.mp4");

    QCOMPARE(ns("euro cup - real madrid 2016 DVD.mp4"), "euro cup - ReadMadrid 2016 DVD.mp4");
  }
};

void NameStandardizerTest::test_SpaceBeforeOrAfterComma() {
  QCOMPARE(ns("A, B"), "A, B");
  QCOMPARE(ns("A , B"), "A, B");
  QCOMPARE(ns("A ,B"), "A, B");
  QCOMPARE(ns("A,  B"), "A, B");
}
void NameStandardizerTest::test_SpaceBeforeOrAfterExclamationMark() {
  QCOMPARE(ns("A! B"), "A! B");
  QCOMPARE(ns("A ! B"), "A! B");
  QCOMPARE(ns("A !B"), "A! B");
  QCOMPARE(ns("A!  B"), "A! B");
}
void NameStandardizerTest::test_SpaceBeforeOrAfterHypen() {
  QCOMPARE(ns("A - B"), "A - B");
  QCOMPARE(ns("A  - B"), "A - B");
  QCOMPARE(ns("A -  B"), "A - B");
}

void NameStandardizerTest::test_RemoveMultiHypen() {
  // "---" -> " - ";
  QCOMPARE(ns("A---C"), "A - C");
  // "- " -> " - ";
  QCOMPARE(ns("A -C"), "A - C");
  // " -" -> " - ";
  QCOMPARE(ns("A- C"), "A - C");
  // " – " -> " - ";
  QCOMPARE(ns("A – C"), "A - C");
  QCOMPARE(ns("A- - -C"), "A - C");
  // "- ." -> " - ";
  QCOMPARE(ns("A- .C"), "A.C");
  QCOMPARE(ns("A - .C"), "A.C");
  QCOMPARE(ns("A - "), "A");
}
void NameStandardizerTest::test_RemoveBacket() {
  // leading open brackets {[( delete;
  QCOMPARE(ns("C [A"), "C - A");
  QCOMPARE(ns("C (A"), "C - A");
  QCOMPARE(ns("C {A"), "C - A");
  // close bracket to " - ";
  QCOMPARE(ns("C A]E"), "C A - E");
  QCOMPARE(ns("C A)E"), "C A - E");
  QCOMPARE(ns("C A}E"), "C A - E");
}

#include "NameStandardizerTest.moc"
REGISTER_TEST(NameStandardizerTest, false)
