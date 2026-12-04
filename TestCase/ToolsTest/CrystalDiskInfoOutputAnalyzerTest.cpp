#include <QtTest/QtTest>
#include "PlainTestSuite.h"

#include "BeginToExposePrivateMember.h"
#include "CrystalDiskInfoOutputAnalyzer.h"
#include "EndToExposePrivateMember.h"

class CrystalDiskInfoOutputAnalyzerTest : public PlainTestSuite {
  Q_OBJECT
public:
private:
  QString s_rawContents_time1, s_rawContents_time2;

private slots:
  void initTestCase() {
    QVERIFY(CrystalDiskInfoOutputAnalyzer::s_smartPatternHDD.isValid());
    QVERIFY(CrystalDiskInfoOutputAnalyzer::s_smartPatternSSD.isValid());
    QVERIFY(CrystalDiskInfoOutputAnalyzer::s_datePat.isValid());
    QVERIFY(CrystalDiskInfoOutputAnalyzer::s_diskStartPat.isValid());
    QVERIFY(CrystalDiskInfoOutputAnalyzer::s_smartHeaderPat.isValid());

    s_rawContents_time1 = R"(
----------------------------------------------------------------------------
CrystalDiskInfo 9.7.1 Aoi Edition x64 (C) 2008-2025 hiyohiyo
                                Crystal Dew World: https://crystalmark.info/
----------------------------------------------------------------------------

    OS : Windows 10 Home 22H2 [10.0 Build 19045] (x64)
  Date : 2026/12/02 19:27:40

-- Controller Map ----------------------------------------------------------
 + Standard SATA AHCI Controller [ATA]
   - Samsung SSD 870 QVO 4TB
   - ST8000VX004-2M1101
   - MB014000GWTFF

-- Disk List ---------------------------------------------------------------
 (05) ST18000NM000J-2TV103 : 18000.2 GB [5/7/0, sa1]
 (06) WDC  WUH721818ALE6L4 : 18000.2 GB [6/9/0, sa1]
----------------------------------------------------------------------------
 (05) ST18000NM000J-2TV103
----------------------------------------------------------------------------
           Model : ST18000NM000J-2TV103
        Firmware : SN01
   Serial Number : ZR52JSQW
       Disk Size : 18000.2 GB (8.4/137.4/18000.2/18000.2)
     Buffer Size : Unknown
     Queue Depth : 32
    # of Sectors : 35156656128
   Rotation Rate : 7200 RPM
       Interface : UASP (Serial ATA)
   Major Version : ACS-4
   Minor Version : ----
   Transfer Mode : SATA/600 | SATA/600
  Power On Hours : 5844 hours
  Power On Count : 31 count
     Temperature : 31 C (87 F)
   Health Status : Good
        Features : S.M.A.R.T., NCQ, Streaming, GPL
       APM Level : ----
       AAM Level : ----
    Drive Letter : G:

-- S.M.A.R.T. --------------------------------------------------------------
ID Cur Wor Thr RawValues(6) Attribute Name
01 _82 _64 _44 000008FD2E90 Read Error Rate

----------------------------------------------------------------------------
 (06) WDC  WUH721818ALE6L4
----------------------------------------------------------------------------
           Model : WDC  WUH721818ALE6L4
        Firmware : PCGNW232
   Serial Number : 3FHDSZXT
       Disk Size : 18000.2 GB (8.4/137.4/18000.2/18000.2)
     Buffer Size : Unknown
     Queue Depth : 32
    # of Sectors : 35156656128
   Rotation Rate : 7200 RPM
       Interface : UASP (Serial ATA)
   Major Version : ACS-4
   Minor Version : ACS-4 published, ANSI INCITS 529-2018
   Transfer Mode : SATA/600 | SATA/600
  Power On Hours : 9063 hours
  Power On Count : 41 count
     Temperature : 31 C (87 F)
   Health Status : Good
        Features : S.M.A.R.T., APM, NCQ, Streaming, GPL
       APM Level : 00FEh [OFF]
       AAM Level : ----
    Drive Letter : H:

-- S.M.A.R.T. --------------------------------------------------------------
ID Cur Wor Thr RawValues(6) Attribute Name
01 100 100 __1 000000000000 Read Error Rate
02 135 135 _54 000000000064 Throughput Performance

-- IDENTIFY_DEVICE ---------------------------------------------------------
        )";

    s_rawContents_time2 = R"(----------------------------------------------------------------------------
CrystalDiskInfo 9.7.1 Aoi Edition x64 (C) 2008-2025 hiyohiyo
                                Crystal Dew World: https://crystalmark.info/
----------------------------------------------------------------------------

    OS : Windows 10 Home 22H2 [10.0 Build 19045] (x64)
  Date : 2026/12/02 21:14:21

-- Controller Map ----------------------------------------------------------
 + Standard SATA AHCI Controller [ATA]
   - Samsung SSD 870 QVO 4TB
   - ST8000VX004-2M1101
   - MB014000GWTFF
 - Microsoft Storage Spaces Controller [SCSI]
 - USB Attached SCSI (UAS) Mass Storage Device [SCSI]
 + Standard NVM Express Controller [SCSI]
   - ZHITAI Ti600 1TB
 - Xvdd SCSI Miniport [SCSI]
 + Standard NVM Express Controller [SCSI]
   - Lexar SSD ARES 4TB
 + USB Attached SCSI (UAS) Mass Storage Device [SCSI]
   - ASMT 2115 SCSI Disk Device
 + USB Attached SCSI (UAS) Mass Storage Device [SCSI]
   - ASMT 2115 SCSI Disk Device

-- Disk List ---------------------------------------------------------------
 (06) WDC  WUH721818ALE6L4 : 18000.2 GB [5/4/0, sa1]
 (07) WDC  WUH721818ALE6L4 : 18000.2 GB [6/5/0, sa1]

----------------------------------------------------------------------------
 (06) WDC  WUH721818ALE6L4
----------------------------------------------------------------------------
           Model : WDC  WUH721818ALE6L4
        Firmware : PCGNW232
   Serial Number : 3GG19NKE
       Disk Size : 18000.2 GB (8.4/137.4/18000.2/18000.2)
     Buffer Size : Unknown
     Queue Depth : 32
    # of Sectors : 35156656128
   Rotation Rate : 7200 RPM
       Interface : UASP (Serial ATA)
   Major Version : ACS-4
   Minor Version : ACS-4 published, ANSI INCITS 529-2018
   Transfer Mode : SATA/600 | SATA/600
  Power On Hours : 851 hours
  Power On Count : 45 count
     Temperature : 32 C (89 F)
   Health Status : Good
        Features : S.M.A.R.T., APM, NCQ, Streaming, GPL
       APM Level : 00FEh [OFF]
       AAM Level : ----
    Drive Letter :

-- S.M.A.R.T. --------------------------------------------------------------
ID Cur Wor Thr RawValues(6) Attribute Name
01 100 100 __1 000000000000 Read Error Rate
02 137 137 _54 00000000005C Throughput Performance
03 _83 _83 __1 000701630161 Spin-Up Time

-- IDENTIFY_DEVICE ---------------------------------------------------------
)"; // smart块后必须有空行
  }

  void AnalyzeSmartSection_SSD_ok() {
    const QString smartRawContentsSSD{R"(ID RawValues(6) Attribute Name
01 000000000000 Critical Warning
02 000000000149 Composite Temperature
03 000000000064 Available Spare
04 000000000001 Available Spare Threshold
05 000000000002 Percentage Used
06 00000062C492 Data Units Read
07 00000128A4AC Data Units Written
08 000005411B54 Host Read Commands
09 00000B525456 Host Write Commands
0A 00000000011A Controller Busy Time
0B 000000000083 Power Cycles
0C 000000000CFD Power On Hours
0D 000000000008 Unsafe Shutdowns
0E 000000000000 Media and Data Integrity Errors
0F 000000000000 Number of Error Information Log Entries
10 000000000000 Warning Composite Temperature Time
11 000000000000 Critical Composite Temperature Time
12 000000000149 Temperature Sensor 1
13 00000000013B Temperature Sensor 2
1A 000000000000 Thermal Management Temperature 1 Transition Count
1B 000000000000 Thermal Management Temperature 2 Transition Count
1C 000000000000 Total Time For Thermal Management Temperature 1
1D 000000000000 Total Time For Thermal Management Temperature 2)"};
    const SmartAttribute2Values expectedValue{
                                              {"Critical Warning", SmartMeasurement{1, 0, 0, 0, 0x000000000000}},
                                              {"Composite Temperature", SmartMeasurement{2, 0, 0, 0, 0x000000000149}},
                                              {"Available Spare", SmartMeasurement{3, 0, 0, 0, 0x000000000064}},
                                              {"Available Spare Threshold", SmartMeasurement{4, 0, 0, 0, 0x000000000001}},
                                              {"Percentage Used", SmartMeasurement{5, 0, 0, 0, 0x000000000002}},
                                              {"Data Units Read", SmartMeasurement{6, 0, 0, 0, 0x00000062C492}},
                                              {"Data Units Written", SmartMeasurement{7, 0, 0, 0, 0x00000128A4AC}},
                                              {"Host Read Commands", SmartMeasurement{8, 0, 0, 0, 0x000005411B54}},
                                              {"Host Write Commands", SmartMeasurement{9, 0, 0, 0, 0x00000B525456}},
                                              {"Controller Busy Time", SmartMeasurement{10, 0, 0, 0, 0x00000000011A}},
                                              {"Power Cycles", SmartMeasurement{11, 0, 0, 0, 0x000000000083}},
                                              {"Power On Hours", SmartMeasurement{12, 0, 0, 0, 0x000000000CFD}},
                                              {"Unsafe Shutdowns", SmartMeasurement{13, 0, 0, 0, 0x000000000008}},
                                              {"Media and Data Integrity Errors", SmartMeasurement{14, 0, 0, 0, 0x000000000000}},
                                              {"Number of Error Information Log Entries", SmartMeasurement{15, 0, 0, 0, 0x000000000000}},
                                              {"Warning Composite Temperature Time", SmartMeasurement{16, 0, 0, 0, 0x000000000000}},
                                              {"Critical Composite Temperature Time", SmartMeasurement{17, 0, 0, 0, 0x000000000000}},
                                              {"Temperature Sensor 1", SmartMeasurement{18, 0, 0, 0, 0x000000000149}},
                                              {"Temperature Sensor 2", SmartMeasurement{19, 0, 0, 0, 0x00000000013B}},
                                              {"Thermal Management Temperature 1 Transition Count", SmartMeasurement{26, 0, 0, 0, 0x000000000000}},
                                              {"Thermal Management Temperature 2 Transition Count", SmartMeasurement{27, 0, 0, 0, 0x000000000000}},
                                              {"Total Time For Thermal Management Temperature 1", SmartMeasurement{28, 0, 0, 0, 0x000000000000}},
                                              {"Total Time For Thermal Management Temperature 2", SmartMeasurement{29, 0, 0, 0, 0x000000000000}},
                                              };
    const SmartAttribute2Values actualValue = CrystalDiskInfoOutputAnalyzer::AnalyzeSmartSection(smartRawContentsSSD);
    QCOMPARE(smartRawContentsSSD.trimmed().count('\n'), 23); // Ensure we have 23 lines of SMART data
    QCOMPARE(actualValue.size(), 23);                        // Currently returns an empty dict, adjust as needed
    QCOMPARE(actualValue, expectedValue);
  }

  void AnalyzeSmartSection_HDD_ok() {
    const QString smartRawContentsHDD{R"(ID Cur Wor Thr RawValues(6) Attribute Name
01 _82 _64 _44 000008FD2E90 Read Error Rate
03 _90 _90 __0 000000000000 Spin-Up Time
04 100 100 _20 000000000388 Start/Stop Count
05 100 100 _10 000000000000 Reallocated Sectors Count
07 _76 _60 _45 00000248C0ED Seek Error Rate
09 _94 _94 __0 0000000016D4 Power-On Hours
0A 100 100 _97 000000000000 Spin Retry Count
0C 100 100 _20 00000000001F Power Cycle Count
12 100 100 _50 000000000000 Vendor Specific
BB 100 100 __0 000000000000 Reported Uncorrectable Errors
BC 100 _97 __0 000200020007 Command Timeout
BE _69 _53 __0 00001F1E001F Airflow Temperature
C0 100 100 __0 000000000003 Power-off Retract Count
C1 _99 _99 __0 00000000086C Load/Unload Cycle Count
C2 _31 _47 __0 000C0000001F Temperature
C5 100 100 __0 000000000000 Current Pending Sector Count
C6 100 100 __0 000000000000 Uncorrectable Sector Count
C7 200 200 __0 000000000000 UltraDMA CRC Error Count
C8 100 100 __1 000000000000 Write Error Rate
F0 100 253 __0 987A0000016C Head Flying Hours
F1 100 253 __0 000948A05B27 Total Host Writes
F2 100 253 __0 0037FC69C2D8 Total Host Reads)"};
    const SmartAttribute2Values expectedValue{
                                              {"Read Error Rate", SmartMeasurement{1, 82, 64, 44, 0x000008FD2E90}},
                                              {"Spin-Up Time", SmartMeasurement{3, 90, 90, 0, 0x000000000000}},
                                              {"Start/Stop Count", SmartMeasurement{4, 100, 100, 20, 0x000000000388}},
                                              {"Reallocated Sectors Count", SmartMeasurement{5, 100, 100, 10, 0x000000000000}},
                                              {"Seek Error Rate", SmartMeasurement{7, 76, 60, 45, 0x00000248C0ED}},
                                              {"Power-On Hours", SmartMeasurement{9, 94, 94, 0, 0x0000000016D4}},
                                              {"Spin Retry Count", SmartMeasurement{10, 100, 100, 97, 0x000000000000}},
                                              {"Power Cycle Count", SmartMeasurement{12, 100, 100, 20, 0x00000000001F}},
                                              {"Vendor Specific", SmartMeasurement{18, 100, 100, 50, 0x000000000000}},
                                              {"Reported Uncorrectable Errors", SmartMeasurement{187, 100, 100, 0, 0x000000000000}},
                                              {"Command Timeout", SmartMeasurement{188, 100, 97, 0, 0x000200020007}},
                                              {"Airflow Temperature", SmartMeasurement{190, 69, 53, 0, 0x00001F1E001F}},
                                              {"Power-off Retract Count", SmartMeasurement{192, 100, 100, 0, 0x000000000003}},
                                              {"Load/Unload Cycle Count", SmartMeasurement{193, 99, 99, 0, 0x00000000086C}},
                                              {"Temperature", SmartMeasurement{194, 31, 47, 0, 0x000C0000001F}},
                                              {"Current Pending Sector Count", SmartMeasurement{197, 100, 100, 0, 0x000000000000}},
                                              {"Uncorrectable Sector Count", SmartMeasurement{198, 100, 100, 0, 0x000000000000}},
                                              {"UltraDMA CRC Error Count", SmartMeasurement{199, 200, 200, 0, 0x000000000000}},
                                              {"Write Error Rate", SmartMeasurement{200, 100, 100, 1, 0x000000000000}},
                                              {"Head Flying Hours", SmartMeasurement{240, 100, 253, 0, 0x987A0000016C}},
                                              {"Total Host Writes", SmartMeasurement{241, 100, 253, 0, 0x000948A05B27}},
                                              {"Total Host Reads", SmartMeasurement{242, 100, 253, 0, 0x0037FC69C2D8}},
                                              };
    const SmartAttribute2Values actualValue = CrystalDiskInfoOutputAnalyzer::AnalyzeSmartSection(smartRawContentsHDD);
    QCOMPARE(smartRawContentsHDD.trimmed().count('\n'), 22); // Ensure we have 22 lines of SMART data
    QCOMPARE(actualValue.size(), 22);                        // Currently returns an empty dict, adjust as needed
    QCOMPARE(actualValue, expectedValue);
  }

  void AnalyzeAFileContents_ok() {
    qint64 expectTimeStamp = 1796210860000;        // 毫秒级
    QString generalInfoBlockZR52JSQW{R"(           Model : ST18000NM000J-2TV103
        Firmware : SN01
   Serial Number : ZR52JSQW
       Disk Size : 18000.2 GB (8.4/137.4/18000.2/18000.2)
     Buffer Size : Unknown
     Queue Depth : 32
    # of Sectors : 35156656128
   Rotation Rate : 7200 RPM
       Interface : UASP (Serial ATA)
   Major Version : ACS-4
   Minor Version : ----
   Transfer Mode : SATA/600 | SATA/600
  Power On Hours : 5844 hours
  Power On Count : 31 count
     Temperature : 31 C (87 F)
   Health Status : Good
        Features : S.M.A.R.T., NCQ, Streaming, GPL
       APM Level : ----
       AAM Level : ----
    Drive Letter : G:)"};
    QString generalInfoBlock3FHDSZXT{R"(           Model : WDC  WUH721818ALE6L4
        Firmware : PCGNW232
   Serial Number : 3FHDSZXT
       Disk Size : 18000.2 GB (8.4/137.4/18000.2/18000.2)
     Buffer Size : Unknown
     Queue Depth : 32
    # of Sectors : 35156656128
   Rotation Rate : 7200 RPM
       Interface : UASP (Serial ATA)
   Major Version : ACS-4
   Minor Version : ACS-4 published, ANSI INCITS 529-2018
   Transfer Mode : SATA/600 | SATA/600
  Power On Hours : 9063 hours
  Power On Count : 41 count
     Temperature : 31 C (87 F)
   Health Status : Good
        Features : S.M.A.R.T., APM, NCQ, Streaming, GPL
       APM Level : 00FEh [OFF]
       AAM Level : ----
    Drive Letter : H:)"};

    SerialNumber2Property expectSerial2MeasuresTbl //
        {
         {"ZR52JSQW",
          CrystalDiskInfo{generalInfoBlockZR52JSQW, SmartAttribute2Values{
                                                                          {"Read Error Rate", SmartMeasurement{1, 82, 64, 44, 0x000008FD2E90}},
                                                                          }}},
         {"3FHDSZXT",
          CrystalDiskInfo{generalInfoBlock3FHDSZXT, SmartAttribute2Values{
                                                    {"Read Error Rate", SmartMeasurement{1, 100, 100, 1, 0x000000000000}},
                                                    {"Throughput Performance", SmartMeasurement{2, 135, 135, 54, 0x000000000064}},
                                                    }}},
         };

    std::pair<int, SerialNumber2Property> expectValue{expectTimeStamp, expectSerial2MeasuresTbl};

    std::pair<int, SerialNumber2Property> actualValue = CrystalDiskInfoOutputAnalyzer::AnalyzeAFileContents(s_rawContents_time1);

    for (auto it = actualValue.second.cbegin(); it != actualValue.second.cend(); ++it) {
      qDebug() << "act general:" << it.value().generalInfoBlock;
    }
    for (auto it = expectValue.second.cbegin(); it != expectValue.second.cend(); ++it) {
      qDebug() << "exp general:"  << it.value().generalInfoBlock;
    }

    QCOMPARE(actualValue, expectValue);
  }

  void test_AnalyzeBatchFiles() {
    CrystalDiskInfoOutputAnalyzer analyzer;

    QStringList rawContentsList;
    QCOMPARE(analyzer.AnalyzeBatchFiles(rawContentsList), 0);
    rawContentsList.append(s_rawContents_time1);
    QCOMPARE(analyzer.AnalyzeBatchFiles(rawContentsList), 1);
    QCOMPARE(analyzer.AnalyzeBatchFiles(rawContentsList), 0);

    rawContentsList.append(s_rawContents_time2);
    QCOMPARE(analyzer.AnalyzeBatchFiles(rawContentsList), 1);

    QCOMPARE(analyzer.m_diskInfoTimeVary.size(), 2);
    // s_rawContents_time1  2026/12/02 19:27:40  1796210860000
    // s_rawContents_time2  2026/12/02 21:14:21  1796217261000
    QCOMPARE(analyzer.m_diskInfoTimeVary.keys(), (QList<qint64>{1796210860000, 1796217261000}));
  }
};

#include "CrystalDiskInfoOutputAnalyzerTest.moc"
REGISTER_TEST(CrystalDiskInfoOutputAnalyzerTest, false)
