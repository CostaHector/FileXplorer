#include <QtTest/QtTest>
#include "PlainTestSuite.h"

#include "BeginToExposePrivateMember.h"
#include "DuplicateVideoGroupsModel.h"
#include "EndToExposePrivateMember.h"

#include "DataFormatter.h"
#include "VideoPlayerKey.h"
#include "Configuration.h"

class DuplicateVideoGroupsModelTest : public PlainTestSuite {
  Q_OBJECT
 public:
 private slots:
  void default_construct_ok() {
    // with configs
    setConfig(VideoPlayerKey::DUPLICATE_FINDER_DEVIATION_FILESIZE, 1 * 1024);  // 1 kB
    setConfig(VideoPlayerKey::DUPLICATE_FINDER_DEVIATION_DURATION, 1 * 1000);  // 1 s
    {
      DuplicateVideoGroupsModel model;
      model.initGroupMember(DuplicateVideoDetectionCriteria::DVCriteriaE::SIZE, 1 * 1024, 1 * 1000);
      QCOMPARE(model.rowCount(), 0);
      QCOMPARE(model.columnCount(), 2);
      QCOMPARE(model.m_currentDiffer, DuplicateVideoDetectionCriteria::DVCriteriaE::SIZE);
      QCOMPARE(model.m_deviationSz, 1 * 1024);
      QCOMPARE(model.m_deviationDur, 1 * 1000);
      QCOMPARE(model.headerData(0, Qt::Horizontal, Qt::DisplayRole).toString(), "Count");
      QCOMPARE(model.headerData(1, Qt::Horizontal, Qt::DisplayRole).toString(), "SIZE");
    }

    // with no config
    Configuration().clear();
    {
      DuplicateVideoGroupsModel model;
      QCOMPARE(model.m_deviationDur, 2 * 1000);
      QCOMPARE(model.m_deviationSz, 2 * 1024);
    }
  }

  void differTypeChangeOnly_ok() {
    DuplicateVideoGroupsModel model;
    QCOMPARE(model.m_currentDiffer, DuplicateVideoDetectionCriteria::DVCriteriaE::SIZE);

    DupVidMetaInfoList testData = {
        //
        {"v1.mp4", 1024, 10000, 0, "/v1.mp4", "hash1"},  //
        {"v2.mp4", 2048, 20000, 0, "/v2.mp4", "hash2"},  //
    };                                                         //
    model.onDuplicateVideosListChanged(testData);

    QCOMPARE(model.m_currentDiffer, DuplicateVideoDetectionCriteria::DVCriteriaE::SIZE);
    QCOMPARE(model.headerData(1, Qt::Horizontal, Qt::DisplayRole).toString(), "SIZE");

    model.setDifferType(DuplicateVideoDetectionCriteria::DVCriteriaE::DURATION);
    QCOMPARE(model.m_currentDiffer, DuplicateVideoDetectionCriteria::DVCriteriaE::DURATION);
    QCOMPARE(model.headerData(1, Qt::Horizontal, Qt::DisplayRole).toString(), "DURATION");

    model.setDifferType(DuplicateVideoDetectionCriteria::DVCriteriaE::SIZE);
    QCOMPARE(model.m_currentDiffer, DuplicateVideoDetectionCriteria::DVCriteriaE::SIZE);
    QCOMPARE(model.headerData(1, Qt::Horizontal, Qt::DisplayRole).toString(), "SIZE");
  }

  void DeviationSizeChangeOnly_ok() {
    Configuration().clear();

    DuplicateVideoGroupsModel model;
    model.setDifferType(DuplicateVideoDetectionCriteria::DVCriteriaE::SIZE);

    DupVidMetaInfoList testData = {
        {"v1.mp4", 1000, 1000, 0, "/v1.mp4", "hash1"},  //
        {"v2.mp4", 1000, 1000, 0, "/v2.mp4", "hash2"},  //
        {"v3.mp4", 1001, 1000, 0, "/v3.mp4", "hash3"},  //
        {"v4.mp4", 2000, 2000, 0, "/v4.mp4", "hash4"},  //
        {"v5.mp4", 2000, 2000, 0, "/v5.mp4", "hash5"},  //
    };

    model.onDuplicateVideosListChanged(testData);
    QCOMPARE(model.rowCount(), 2);

    model.setDeviationSize(500);
    QCOMPARE(model.rowCount(), 2);

    // deviation large enough round(2000/4001) = round(0.499) = 0
    model.setDeviationSize(4001);
    QCOMPARE(model.rowCount(), 1);
  }

  void deviationDurationChange_only_ok() {
    DuplicateVideoGroupsModel model;
    model.initGroupMember(DuplicateVideoDetectionCriteria::DVCriteriaE::DURATION, 1 * 1024, 1050); // 1050ms
    QCOMPARE(model.setDifferType(DuplicateVideoDetectionCriteria::DVCriteriaE::DURATION), 0);
    QCOMPARE(model.rowCount(), 0);

    DupVidMetaInfoList testData = {
        {"v1.mp4", 1000, 1000, 0, "/v1.mp4", "hash1"},  //
        {"v2.mp4", 1000, 1000, 0, "/v2.mp4", "hash2"},  //
        {"v3.mp4", 1000, 1001, 0, "/v3.mp4", "hash3"},  //
        {"v4.mp4", 1000, 2000, 0, "/v4.mp4", "hash4"},  //
        {"v5.mp4", 1000, 2001, 0, "/v5.mp4", "hash5"},  //
    };
    // [1000, 1000, 1001]/1050=1, [2000, 2001]/1050=2
    QCOMPARE(model.onDuplicateVideosListChanged(testData), 2 - 0);
    QCOMPARE(model.rowCount(), 2);

    // [1000, 1000]/1=1000, [1001]/1=1001, [2000]/1=2000, [2001]/1=2001
    model.setDeviationDuration(1);
    QCOMPARE(model.rowCount(), 1);

    // deviation large enough round(2001/4003) = round(0.499) = 0
    model.setDeviationDuration(4003);
    QCOMPARE(model.rowCount(), 1);
  }

  void dataUpdate_increase_decrease_row_count_ok() {
    DuplicateVideoGroupsModel model;
    QCOMPARE(model.rowCount(), 0);
    QCOMPARE(model.m_currentDiffer, DuplicateVideoDetectionCriteria::DVCriteriaE::SIZE);
    model.initGroupMember(DuplicateVideoDetectionCriteria::DVCriteriaE::SIZE, 2048, 1000); // 2 kB

    // 1th
    DupVidMetaInfoList testData1 = {
        {"v1.mp4", 1024, 10000, 0, "/v1.mp4", "hash1"},             //
        {"v1_dup.mp4", 1024, 10000, 0, "/v1_dup.mp4", "hash1_dup"}  //
    };
    // [1024, 1024] round 2048=1
    model.onDuplicateVideosListChanged(testData1);
    QCOMPARE(model.rowCount(), 1);

    // 2nd
    DupVidMetaInfoList testData2 = {
        {"v1.mp4", 1024, 10000, 0, "/v1.mp4", "hash1"},                 //
        {"v1_dup.mp4", 1024, 10000, 0, "/v1_dup.mp4", "hash1_dup"},     //
        {"v2.mp4", 4096 - 1, 20000, 0, "/v2.mp4", "hash2"},             //
        {"v2_dup.mp4", 4096 - 1, 20000, 0, "/v2_dup.mp4", "hash2_dup"}  //
    };
    // [1024, 1024] round 2048=1, [4096-1, 4096-1] round 2048=2
    model.onDuplicateVideosListChanged(testData2);
    QCOMPARE(model.rowCount(), 2);

    // 3rd
    DupVidMetaInfoList testData3 = {
        //
        {"v2.mp4", 2048, 20000, 0, "/v2.mp4", "hash2"},             //
        {"v2_dup.mp4", 2048, 20000, 0, "/v2_dup.mp4", "hash2_dup"}  //
    };
    model.onDuplicateVideosListChanged(testData3);
    QCOMPARE(model.rowCount(), 1);

    // 4th
    model.onDuplicateVideosListChanged({});
    QCOMPARE(model.rowCount(), 0);
  }

  void mismatch_devUnchange_willNotModifyGrouped_ok() {
    DuplicateVideoGroupsModel model;
    QCOMPARE(model.m_groupedVidLstArrChangedTimesInTestCase, 0);
    QCOMPARE(model.m_currentDiffer, DuplicateVideoDetectionCriteria::DVCriteriaE::SIZE);
    QCOMPARE(model.setDifferType(DuplicateVideoDetectionCriteria::DVCriteriaE::SIZE), 0);
    QCOMPARE(model.setDeviationDuration(model.m_deviationDur), 0);
    QCOMPARE(model.setDeviationSize(model.m_deviationSz), 0);
    QCOMPARE(model.m_groupedVidLstArrChangedTimesInTestCase, 0);

    QCOMPARE(model.setDifferType(DuplicateVideoDetectionCriteria::DVCriteriaE::DURATION), 0); // here modify grouped list once
    QCOMPARE(model.m_groupedVidLstArrChangedTimesInTestCase, 1);
    QCOMPARE(model.setDifferType(DuplicateVideoDetectionCriteria::DVCriteriaE::DURATION), 0);
    QCOMPARE(model.setDeviationSize(model.m_deviationSz), 0);
    QCOMPARE(model.setDeviationDuration(model.m_deviationDur), 0);
    QCOMPARE(model.m_groupedVidLstArrChangedTimesInTestCase, 1);
  }

  void dataUpdate_and_differ_type_and_deviation_ok() {
    Configuration().clear();

    DuplicateVideoGroupsModel model;
    QCOMPARE(model.m_currentDiffer, DuplicateVideoDetectionCriteria::DVCriteriaE::SIZE);
    QCOMPARE(model.m_deviationDur, 2 * 1000);  // 2s
    QCOMPARE(model.m_deviationSz, 2 * 1024);   // 2kB

    // name, sz, dur, date, abspath, hash, exists
    // sz rounding group:  [1k, 1k, 2k, 2k]/2048=1, [3k]/2048=2 => only 1 group
    // dur rounding group: [10s, 10s]/2s=2, [20s, 20s]/2s=10, [30s]/2s=15 => 2 groups
    DupVidMetaInfoList testData = {
        {"video1.mp4", 1024, 10000, 0, "/path/video1.mp4", "hash1"},  //
        {"video2.mp4", 1024, 10000, 0, "/path/video2.mp4", "hash2"},  //
        {"video3.mp4", 2048, 20000, 0, "/path/video3.mp4", "hash3"},  //
        {"video4.mp4", 2048, 20000, 0, "/path/video4.mp4", "hash4"},  //
        {"video5.mp4", 3072, 30000, 0, "/path/video5.mp4", "hash5"},  //
    };
    // 1 by default size group
    QCOMPARE(model.onDuplicateVideosListChanged(testData), 1); // only init SIZE dimension
    QCOMPARE(model.rowCount(), 1);  // now row=1
    QCOMPARE(model.m_groupedVidLstArr[(int)DuplicateVideoDetectionCriteria::DVCriteriaE::SIZE].size(), 1);
    QCOMPARE(model.m_groupedVidLstArr[(int)DuplicateVideoDetectionCriteria::DVCriteriaE::DURATION].size(), 0);
    QCOMPARE(model.m_groupedVidLstArr[(int)DuplicateVideoDetectionCriteria::DVCriteriaE::SIZE_AND_DURATION].size(), 0);
    QCOMPARE(model.m_groupedVidLstArr[(int)DuplicateVideoDetectionCriteria::DVCriteriaE::GROUP_ID].size(), 0);

    QCOMPARE(model.headerData(1, Qt::Horizontal, Qt::DisplayRole).toString(), "SIZE");
    QCOMPARE(model.data(model.index(0, 0)).toInt(), 4);                          // count=4, [1k, 1k, 2k, 2k]
    QCOMPARE(model.data(model.index(0, 1)).toString(), DataFormatter::formatFileSizeGMKB(1024)); // SIZE of first element
    QCOMPARE(model.setDifferType(DuplicateVideoDetectionCriteria::DVCriteriaE::SIZE), 0);  // already group by size, skip
    decltype(model.m_groupedVidLstArr[0]) groupedVidLstBySizeBkp = model.m_groupedVidLstArr[(int)DuplicateVideoDetectionCriteria::DVCriteriaE::SIZE];

    // 2 switch to duration group
    QCOMPARE(model.setDifferType(DuplicateVideoDetectionCriteria::DVCriteriaE::DURATION), 2 - 1);  // now row=2, differ=2-1
    QCOMPARE(model.m_currentDiffer, DuplicateVideoDetectionCriteria::DVCriteriaE::DURATION);
    QCOMPARE(model.rowCount(), 2);
    QCOMPARE(model.headerData(1, Qt::Horizontal, Qt::DisplayRole).toString(), "DURATION");

    QCOMPARE(model.data(model.index(0, 0)).toInt(), 2);                              // count=2, [10s, 10s]
    QCOMPARE(model.data(model.index(0, 1)).toString(), DataFormatter::formatDurationISO(10000)); // DURATION of first element
    QCOMPARE(model.setDifferType(DuplicateVideoDetectionCriteria::DVCriteriaE::DURATION), 0);  // already group by duration, skip
    decltype(model.m_groupedVidLstArr[0]) groupedVidLstByDurationBkp = model.m_groupedVidLstArr[(int)DuplicateVideoDetectionCriteria::DVCriteriaE::DURATION];

    // 3 switch back to size group
    QCOMPARE(model.setDifferType(DuplicateVideoDetectionCriteria::DVCriteriaE::SIZE), -1);  // now row=1, differ=1-2
    QCOMPARE(model.m_groupedVidLstArr[(int)DuplicateVideoDetectionCriteria::DVCriteriaE::SIZE], groupedVidLstBySizeBkp);
    QCOMPARE(model.m_currentDiffer, DuplicateVideoDetectionCriteria::DVCriteriaE::SIZE);

    {
      // 4. Deviation Size changed/unchange behavior ok
      QCOMPARE(model.setDeviationDuration(60 * 1000), 0);  // current differ by mismatch duration, dev duration still changed to 60s
      QCOMPARE(model.m_deviationDur, 60 * 1000);
      QCOMPARE(model.setDeviationSize(model.m_deviationSz), 0);  // dev size unchange at all
      QCOMPARE(model.m_groupedVidLstArr[(int)DuplicateVideoDetectionCriteria::DVCriteriaE::SIZE], groupedVidLstBySizeBkp);

      // 4.1 deviation large enough all elements in one group
      // sz rounding group:  [1k, 1k, 2k, 2k, 3k]/10M=0 => 1 group
      QCOMPARE(model.setDeviationSize(10 * 1024 * 1024), 1 - 1);  // dev size change to 10MB, row = 1
      QCOMPARE(model.rowCount(), 1);
      QCOMPARE(model.data(model.index(0, 0)).toInt(), 5);     // count = 5
      QCOMPARE(model.data(model.index(0, 1)).toString(), DataFormatter::formatFileSizeGMKB(1024));  // count = 5

      // 4.2 group with 3 elements ahead of group with 2 elements
      // sz rounding group:  [1k, 1k]/2.5k = 0, [2k, 2k, 3k]/2.5k=1 => 2 group
      QCOMPARE(model.setDeviationSize(2048 + 512), 2 - 1);  // dev size change to 1kB, row = 2
      QCOMPARE(model.rowCount(), 2);
      QCOMPARE(model.data(model.index(0, 0)).toInt(), 3);  // [2k, 2k, 3k] count = 2,
      QCOMPARE(model.data(model.index(0, 1)).toString(), DataFormatter::formatFileSizeGMKB(2048));
      QCOMPARE(model.data(model.index(1, 0)).toInt(), 2);  // [1k, 1k] count = 2
      QCOMPARE(model.data(model.index(1, 1)).toString(), DataFormatter::formatFileSizeGMKB(1024));

      decltype(model.m_groupedVidLstArr[0]) beforeTwiceUpdate = model.m_groupedVidLstArr[(int)DuplicateVideoDetectionCriteria::DVCriteriaE::SIZE];
      // 4.3 data update twice ok
      QCOMPARE(model.onDuplicateVideosListChanged(testData), 0); // 数据量没有变更
      QCOMPARE(model.rowCount(), 2);
      QCOMPARE(model.m_groupedVidLstArr[(int)DuplicateVideoDetectionCriteria::DVCriteriaE::SIZE], beforeTwiceUpdate);
    }

    // 5 switch back to duration group
    // dur rounding group: [10s, 10s]/2s=2, [20s, 20s]/2s=10, [30s]/2s=15 => 2 groups
    QCOMPARE(model.setDeviationDuration(2 * 1000), 0); // currentMode: size, 1s->2s
    QCOMPARE(model.m_deviationDur, 2 * 1000);
    QCOMPARE(model.setDifferType(DuplicateVideoDetectionCriteria::DVCriteriaE::DURATION), 2 - 2);  // rowCount = 2
    QCOMPARE(model.rowCount(), 2);
    QCOMPARE(model.m_groupedVidLstArr[(int)DuplicateVideoDetectionCriteria::DVCriteriaE::DURATION], groupedVidLstByDurationBkp);
    QCOMPARE(model.m_currentDiffer, DuplicateVideoDetectionCriteria::DVCriteriaE::DURATION);
    {
      // 5.1 Deviation Duration changed and unchange ok
      QCOMPARE(model.setDeviationSize(1000 * 1024 * 1024), 0);  // current differ by mismatch size, dev size will still changed to 100MiB
      QCOMPARE(model.m_deviationSz, 1000 * 1024 * 1024);
      QCOMPARE(model.setDeviationDuration(model.m_deviationDur), 0);  // dev duration unchange at all

      // 5.2 deviation large enough all elements in one group
      // duration rounding group:  [10s, 10s, 20s, 20s, 30s]/100s=1 => 1 groups
      QCOMPARE(model.setDeviationDuration(100 * 1000), 1 - 2);  // dev duration change to 100s, row = 1
      QCOMPARE(model.rowCount(), 1);
      QCOMPARE(model.data(model.index(0, 0)).toInt(), 5);  // count = 5
      QCOMPARE(model.data(model.index(0, 1)).toString(), DataFormatter::formatDurationISO(10 * 1000));
      decltype(model.m_groupedVidLstArr[0]) beforeTwiceUpdate  //
          = model.m_groupedVidLstArr[(int)DuplicateVideoDetectionCriteria::DVCriteriaE::DURATION];

      // 5.3 data update twice ok
      QCOMPARE(model.onDuplicateVideosListChanged(testData), 0);  // rowCount = 1
      QCOMPARE(model.m_groupedVidLstArr[(int)DuplicateVideoDetectionCriteria::DVCriteriaE::DURATION], beforeTwiceUpdate);
    }

    // 6 data update to empty ok
    QCOMPARE(model.onDuplicateVideosListChanged({}), 0 - 1);  // rowCount = 1
    QCOMPARE(model.rowCount(), 0);
  }

  void groupingAlgorithms_ok() {
    DupVidMetaInfoList testData = {{"v1.mp4", 1000, 1000, 0, "/v1.mp4", "h1", 1},
                                   {"v2.mp4", 1004, 1003, 0, "/v2.mp4", "h2", 2},
                                   {"v3.mp4", 2000, 2000, 0, "/v3.mp4", "h3", 1},
                                   {"v4.mp4", 2002, 2001, 0, "/v4.mp4", "h4", 2},
                                   {"v5.mp4", 3000, 3000, 0, "/v5.mp4", "h5", 3}};

    GroupedDupVidList groupBySizeLst = DuplicateVideoGroupsModel::getFuzzySizeDuplicateGroups(testData, 10);  // 10 byte
    GroupedDupVidList expectGroupedBySizeLst{
        DupVidMetaInfoList{
            {"v1.mp4", 1000, 1000, 0, "/v1.mp4", "h1", 1},
            {"v2.mp4", 1004, 1003, 0, "/v2.mp4", "h2", 2},
        },
        DupVidMetaInfoList{
            {"v3.mp4", 2000, 2000, 0, "/v3.mp4", "h3", 1},
            {"v4.mp4", 2002, 2001, 0, "/v4.mp4", "h4", 2},
        },
    };
    QCOMPARE(groupBySizeLst, expectGroupedBySizeLst);

    GroupedDupVidList groupByDurationLst = DuplicateVideoGroupsModel::getFuzzyDurationDuplicateGroups(testData, 10);  // 10ms
    GroupedDupVidList expectGroupedByDurationLst{DupVidMetaInfoList{
                                                     {"v1.mp4", 1000, 1000, 0, "/v1.mp4", "h1", 1},
                                                     {"v2.mp4", 1004, 1003, 0, "/v2.mp4", "h2", 2},
                                                 },
                                                 DupVidMetaInfoList{
                                                     {"v3.mp4", 2000, 2000, 0, "/v3.mp4", "h3", 1},
                                                     {"v4.mp4", 2002, 2001, 0, "/v4.mp4", "h4", 2},
                                                 }};
    QCOMPARE(groupByDurationLst, expectGroupedByDurationLst);


    GroupedDupVidList groupByDurationSizeLst = DuplicateVideoGroupsModel::getFuzzySizeDurationDuplicateGroups(testData, 10, 10);
    GroupedDupVidList expectGroupedByDurationSizeLst{DupVidMetaInfoList{
                                                                    {"v1.mp4", 1000, 1000, 0, "/v1.mp4", "h1", 1},
                                                                    {"v2.mp4", 1004, 1003, 0, "/v2.mp4", "h2", 2},
                                                                    },
                                                 DupVidMetaInfoList{
                                                                    {"v3.mp4", 2000, 2000, 0, "/v3.mp4", "h3", 1},
                                                                    {"v4.mp4", 2002, 2001, 0, "/v4.mp4", "h4", 2},
                                                                    }};
    QCOMPARE(groupByDurationSizeLst, expectGroupedByDurationSizeLst);


    GroupedDupVidList groupByGroupIDLst = DuplicateVideoGroupsModel::getGroupIDDuplicateGroups(testData);  // 10ms
    GroupedDupVidList expectGroupedByGroupIDLst{DupVidMetaInfoList{
                                                                    {"v1.mp4", 1000, 1000, 0, "/v1.mp4", "h1", 1},
                                                                    {"v3.mp4", 2000, 2000, 0, "/v3.mp4", "h3", 1},
                                                                    },
                                                 DupVidMetaInfoList{
                                                                    {"v2.mp4", 1004, 1003, 0, "/v2.mp4", "h2", 2},
                                                                    {"v4.mp4", 2002, 2001, 0, "/v4.mp4", "h4", 2},
                                                                    }};
    QCOMPARE(groupByGroupIDLst, expectGroupedByGroupIDLst);
  }
};

#include "DuplicateVideoGroupsModelTest.moc"
REGISTER_TEST(DuplicateVideoGroupsModelTest, false)
