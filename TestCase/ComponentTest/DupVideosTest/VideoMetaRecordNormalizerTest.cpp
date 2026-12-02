#include <QtTest/QtTest>
#include "PlainTestSuite.h"

#include "BeginToExposePrivateMember.h"
#include "VideoMetaRecordNormalizer.h"
#include "EndToExposePrivateMember.h"

using namespace DuplicateVideoMetaInfo;
class VideoMetaRecordNormalizerTest : public PlainTestSuite {
  Q_OBJECT
public:
private slots:
  void parseHelper_ok()
  {
    // ParseFileSize
    QCOMPARE(VideoMetaRecordNormalizer::ParseFileSize("1 GiB"),       (qint64)1073741824);
    QCOMPARE(VideoMetaRecordNormalizer::ParseFileSize("1 MiB"),       (qint64)1048576);
    QCOMPARE(VideoMetaRecordNormalizer::ParseFileSize("1 KiB"),       (qint64)1024);
    QCOMPARE(VideoMetaRecordNormalizer::ParseFileSize("1 B"),         (qint64)1);
    QCOMPARE(VideoMetaRecordNormalizer::ParseFileSize("1.1 GiB"),     (qint64)(1.1 * 1024 * 1024 * 1024));
    QCOMPARE(VideoMetaRecordNormalizer::ParseFileSize("1.2 MiB"),     (qint64)(1.2 * 1024 * 1024));
    QCOMPARE(VideoMetaRecordNormalizer::ParseFileSize("1,002.71 MiB"),(qint64)(1002.71 * 1024 * 1024));
    QCOMPARE(VideoMetaRecordNormalizer::ParseFileSize("1.3 KiB"),     (qint64)(1.3 * 1024));
    QCOMPARE(VideoMetaRecordNormalizer::ParseFileSize("0'0'0'0"),     (qint64)0);
    QCOMPARE(VideoMetaRecordNormalizer::ParseFileSize("1'2'3'4"),     (qint64)1075842052);
    QCOMPARE(VideoMetaRecordNormalizer::ParseFileSize("1' 2' 3' 4"),  (qint64)1075842052);
    QCOMPARE(VideoMetaRecordNormalizer::ParseFileSize("102400"),      (qint64)102400);
    // 失败
    QCOMPARE(VideoMetaRecordNormalizer::ParseFileSize("abc"),         VideoMetaRecordNormalizer::RETURN_VALUE_IF_PARSE_FAILED);

    // ParseDurationToMs
    QCOMPARE(VideoMetaRecordNormalizer::ParseDurationToMs("01:02:03.004"), 3723004);
    // 失败
    QCOMPARE(VideoMetaRecordNormalizer::ParseDurationToMs(" 01:02:03.004"), VideoMetaRecordNormalizer::RETURN_VALUE_IF_PARSE_FAILED);
  }

  void ParseALine_ok() {
    // 空行 默认失败
    QCOMPARE(VideoMetaRecordNormalizer::ParseALine("", 0), (std::make_pair<bool, DVInfo>(false, {})));

    {
      // 1. 复制自 Everything, fullPath; 1
      QCOMPARE(VideoMetaRecordNormalizer::ParseALine("D:/utorrent/aaa.mp4", 0),
               (std::make_pair<bool, DVInfo>(true, DVInfo{"aaa.mp4", 0, 0, 0, "D:/utorrent/aaa.mp4", "", 0})));
      QCOMPARE(VideoMetaRecordNormalizer::ParseALine("D:\\utorrent\\bbb.mp4", 0),
               (std::make_pair<bool, DVInfo>(true, DVInfo{"bbb.mp4", 0, 0, 0, "D:/utorrent/bbb.mp4", "", 0})));
    }

    {
      // 2. 复制自 FileSystemModel, fullPath\t000'0000'0000'0000; 2
      QCOMPARE(VideoMetaRecordNormalizer::ParseALine("D:/utorrent/aaa.mp4\t2.42 GiB", 2),
               (std::make_pair<bool, DVInfo>(true, DVInfo{"aaa.mp4", (qint64)(2.42*1024*1024*1024), 0, 0, "D:/utorrent/aaa.mp4", "", 2})));
      QCOMPARE(VideoMetaRecordNormalizer::ParseALine("D:\\utorrent\\bbb.mp4\t2.42 GiB", 2),
               (std::make_pair<bool, DVInfo>(true, DVInfo{"bbb.mp4", (qint64)(2.42*1024*1024*1024), 0, 0, "D:/utorrent/bbb.mp4", "", 2})));
    }

    {
      // 3. 复制自 MovieDBView, fullPath\000'0000'0000'0000\t00:00:00.000;  3
      QCOMPARE(VideoMetaRecordNormalizer::ParseALine("D:/utorrent/aaa.mp4\t2.42 GiB\t00:00:00.001", 3),
               (std::make_pair<bool, DVInfo>(true, DVInfo{"aaa.mp4", (qint64)(2.42*1024*1024*1024), 1, 0, "D:/utorrent/aaa.mp4", "", 3})));
      QCOMPARE(VideoMetaRecordNormalizer::ParseALine("D:\\utorrent\\bbb.mp4\t2.42 GiB\t00:00:00.001", 3),
               (std::make_pair<bool, DVInfo>(true, DVInfo{"bbb.mp4", (qint64)(2.42*1024*1024*1024), 1, 0, "D:/utorrent/bbb.mp4", "", 3})));

      // 4. 基本已废弃的扩展 fileName\tfileSize\tprePath e.g. aaa.mp4\t2.42 GiB\tD:/utorrent 3
      QCOMPARE(VideoMetaRecordNormalizer::ParseALine("aaa.mp4\t2.42 GiB\tD:/utorrent", 3),
               (std::make_pair<bool, DVInfo>(true, DVInfo{"aaa.mp4", (qint64)(2.42*1024*1024*1024), 0, 0, "D:/utorrent/aaa.mp4", "", 3})));
      QCOMPARE(VideoMetaRecordNormalizer::ParseALine("bbb.mp4\t2.42 GiB\tD:\\utorrent", 3),
               (std::make_pair<bool, DVInfo>(true, DVInfo{"bbb.mp4", (qint64)(2.42*1024*1024*1024), 0, 0, "D:/utorrent/bbb.mp4", "", 3})));
      QCOMPARE(VideoMetaRecordNormalizer::ParseALine("ccc.mp4\t2.42 GiB\tC:/", 3),
               (std::make_pair<bool, DVInfo>(true, DVInfo{"ccc.mp4", (qint64)(2.42*1024*1024*1024), 0, 0, "C:/ccc.mp4", "", 3})));
    }

    {
      // 5. 复制自 ClickableTextBrowser搜索, 记录来自 FdBasedDbModel, fullPath\000'0000'0000'0000\t00:00:00.000\tMD5; 4
      QCOMPARE(VideoMetaRecordNormalizer::ParseALine("D:/utorrent/aaa.mp4\t1'0'0'0\t00:00:00.001\t", 4),
               (std::make_pair<bool, DVInfo>(true, DVInfo{"aaa.mp4", (qint64)(1 * 1024 * 1024 * 1024), 1, 0, "D:/utorrent/aaa.mp4", "", 4})));
      QCOMPARE(VideoMetaRecordNormalizer::ParseALine("D:\\utorrent\\bbb.mp4\t1'0'0'0\t00:00:00.001\t", 4),
               (std::make_pair<bool, DVInfo>(true, DVInfo{"bbb.mp4", (qint64)(1 * 1024 * 1024 * 1024), 1, 0, "D:/utorrent/bbb.mp4", "", 4})));
      // MD5=3, 3*10+2
      static_assert(sizeof("HASHHASHHASHHASHHASHHASHHASHHASH") - 1 == 32, "Must be 32 chars");
      QCOMPARE(VideoMetaRecordNormalizer::ParseALine("D:\\utorrent\\bbb.mp4\t1'0'0'0\t00:00:00.001\tHASHHASHHASHHASHHASHHASHHASHHASH", 4),
               (std::make_pair<bool, DVInfo>(true, DVInfo{"bbb.mp4", (qint64)(1 * 1024 * 1024 * 1024), 1, 0, "D:/utorrent/bbb.mp4", "HASHHASHHASHHASHHASHHASHHASHHASH", 4})));

      // 6. 已经处理好了的, fullPath\tsizeInByte\tdurationInMs\tGroupId  4 以group_id为准而不是行号
      QCOMPARE(VideoMetaRecordNormalizer::ParseALine("D:/utorrent/aaa.mp4\t0'1'0'0\t00:00:00.001\t4", 5),
               (std::make_pair<bool, DVInfo>(true, DVInfo{"aaa.mp4", (qint64)(1 * 1024 * 1024), 1, 0, "D:/utorrent/aaa.mp4", "", 4})));
      QCOMPARE(VideoMetaRecordNormalizer::ParseALine("D:\\utorrent\\bbb.mp4\t0'1'0'0\t00:00:00.001\t4", 5),
               (std::make_pair<bool, DVInfo>(true, DVInfo{"bbb.mp4", (qint64)(1 * 1024 * 1024), 1, 0, "D:/utorrent/bbb.mp4", "", 4})));
    }
  }

  void convert_ok() {
    const QByteArray rawFileContents {
        "path/to/inexist/aaa.mp4\n"
        "path\\to\\inexist\\bbb.mp4\n"
        "\n"
        "aaa.mp4\t1 KiB\tpath/to/inexist\n"
        "bbb.mp4\t1 KiB\tpath\\to\\inexist\n"
        "\n"
        "path/to/inexist/aaa.mp4\t1 KiB\t00:00:00.001\n"
        "path\\to\\inexist\\bbb.mp4\t1 KiB\t00:00:00.001\n"
        "\n"
        "aaa.mp4\t1 KiB\tpath/to/inexist\n"
        "bbb.mp4\t1 KiB\tpath\\to\\inexist\n"
        "ccc.mp4\t1 KiB\tpath/to/inexist/\n"
        "\n"
        "path/to/inexist/aaa.mp4\t0'1'0'0\t00:00:00.001\t\n"
        "path\\to\\inexist\\bbb.mp4\t0'1'0'0\t00:00:00.001\t\n"
        "path\\to\\inexist\\bbb.mp4\t0'1'0'0\t00:00:00.001\tHASHHASHHASHHASHHASHHASHHASHHASH\n"
        "path/to/inexist/aaa.mp4\t0'1'0'0\t00:00:00.001\t4\n" // with GroupId
        "path\\to\\inexist\\bbb.mp4\t0'1'0'0\t00:00:00.001\t4\n"  // with GroupId
    };

    const QByteArray expectOutput {
        "path/to/inexist/aaa.mp4\t0\t0\t\t1\n"
        "path/to/inexist/bbb.mp4\t0\t0\t\t1\n"
        "\n"
        "path/to/inexist/aaa.mp4\t1024\t0\t\t2\n"
        "path/to/inexist/bbb.mp4\t1024\t0\t\t2\n"
        "\n"
        "path/to/inexist/aaa.mp4\t1024\t1\t\t3\n"
        "path/to/inexist/bbb.mp4\t1024\t1\t\t3\n"
        "\n"
        "path/to/inexist/aaa.mp4\t1024\t0\t\t4\n"
        "path/to/inexist/bbb.mp4\t1024\t0\t\t4\n"
        "path/to/inexist/ccc.mp4\t1024\t0\t\t4\n"
        "\n"
        "path/to/inexist/aaa.mp4\t1048576\t1\t\t5\n"
        "path/to/inexist/bbb.mp4\t1048576\t1\t\t5\n"
        "path/to/inexist/bbb.mp4\t1048576\t1\tHASHHASHHASHHASHHASHHASHHASHHASH\t5\n"
        "path/to/inexist/aaa.mp4\t1048576\t1\t\t4\n"
        "path/to/inexist/bbb.mp4\t1048576\t1\t\t4\n"
    };

    const QString rawFileFullPath{"Path/to/MetaInfoRecordNormalizerTest.txt"};
    QCOMPARE(VideoMetaRecordNormalizer::GetNormlizedFileFullPath(rawFileFullPath),
             "Path/to/MetaInfoRecordNormalizerTest.txt.norm.txt");

    VideoMetaRecordNormalizer vrn;
    QCOMPARE(vrn.NormalizeAFile(rawFileContents), (std::pair<int, QByteArray>(0, expectOutput))); // no failed line

    using namespace DuplicateVideoMetaInfo;
    DupVidMetaInfoList expectslst //
        {
         DVInfo{"aaa.mp4", 0, 0, 0, "path/to/inexist/aaa.mp4", "", 1},
         DVInfo{"bbb.mp4", 0, 0, 0, "path/to/inexist/bbb.mp4", "", 1},
         //
         DVInfo{"aaa.mp4", 1024, 0, 0, "path/to/inexist/aaa.mp4", "", 2},
         DVInfo{"bbb.mp4", 1024, 0, 0, "path/to/inexist/bbb.mp4", "", 2},
         //
         DVInfo{"aaa.mp4", 1024, 1, 0, "path/to/inexist/aaa.mp4", "", 3},
         DVInfo{"bbb.mp4", 1024, 1, 0, "path/to/inexist/bbb.mp4", "", 3},
         //
         DVInfo{"aaa.mp4", 1024, 0, 0, "path/to/inexist/aaa.mp4", "", 4},
         DVInfo{"bbb.mp4", 1024, 0, 0, "path/to/inexist/bbb.mp4", "", 4},
         DVInfo{"ccc.mp4", 1024, 0, 0, "path/to/inexist/ccc.mp4", "", 4},
         //
         DVInfo{"aaa.mp4", 1048576, 1, 0, "path/to/inexist/aaa.mp4", "", 5},
         DVInfo{"bbb.mp4", 1048576, 1, 0, "path/to/inexist/bbb.mp4", "", 5},
         DVInfo{"bbb.mp4", 1048576, 1, 0, "path/to/inexist/bbb.mp4", "HASHHASHHASHHASHHASHHASHHASHHASH", 5},
         DVInfo{"aaa.mp4", 1048576, 1, 0, "path/to/inexist/aaa.mp4", "", 4},
         DVInfo{"bbb.mp4", 1048576, 1, 0, "path/to/inexist/bbb.mp4", "", 4},
         };

    DupVidMetaInfoList actualLst = vrn.ParseANormalizedFile(expectOutput, true);
    QCOMPARE(actualLst, expectslst);
  }
};

#include "VideoMetaRecordNormalizerTest.moc"
REGISTER_TEST(VideoMetaRecordNormalizerTest, false)
