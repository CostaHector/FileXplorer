#include "CrystalDiskInfoOutputAnalyzer.h"
#include "FileTool.h"
#include "Logger.h"
#include <QDateTime>
#include <QDir>
#include <QDirIterator>
#include <QFileInfo>
#include <QRegularExpression>

const QRegularExpression CrystalDiskInfoOutputAnalyzer::s_smartPatternHDD{R"(^(?<id>[0-9A-Fa-f]+)\s+)"
                                                                          R"((?<cur>[0-9_]+)\s+)"
                                                                          R"((?<wor>[0-9_]+)\s+)"
                                                                          R"((?<thr>[0-9_]+)\s+)"
                                                                          R"((?<raw_hex>[0-9A-Fa-f]{12})\s+)"
                                                                          R"((?<attr_name>.+)$)"};
const QRegularExpression CrystalDiskInfoOutputAnalyzer::s_smartPatternSSD{R"(^(?<id>[0-9A-Fa-f]+)\s+)"
                                                                          R"((?<raw_hex>[0-9A-Fa-f]{12})\s+)"
                                                                          R"((?<attr_name>.+)$)"};
const QRegularExpression CrystalDiskInfoOutputAnalyzer::s_datePat{R"(^\s*Date\s*:\s*(\d{4}/\d{2}/\d{2}\s+\d{1,2}:\d{1,2}:\d{1,2}))"};
const QRegularExpression CrystalDiskInfoOutputAnalyzer::s_diskStartPat{R"(^\s*\(\d+\)\s+.+)"};
const QRegularExpression CrystalDiskInfoOutputAnalyzer::s_smartHeaderPat{R"(^\s*-- S\.M\.A\.R\.T\. --------------------------------------------------------------)"};

bool CrystalDiskInfoOutputAnalyzer::isLineDiskStart(const QStringList &lines, int lineNo) {
  bool bInputValid{lines.size() >= 3 && 1 <= lineNo && lineNo <= lines.size() - 1};
  if (!bInputValid) {
    return false;
  }
  return s_diskStartPat.match(lines[lineNo]).hasMatch()              //
         && lines[lineNo - 1].count('-') == lines[lineNo - 1].size() //
         && lines[lineNo + 1].count('-') == lines[lineNo + 1].size();
};

// 解析单个 -- S.M.A.R.T. 块, 支持SSD和HDD
SmartAttribute2Values CrystalDiskInfoOutputAnalyzer::AnalyzeSmartSection(const QString &smartRawContentsLF) {
  SmartAttribute2Values diskMeasurements;
  const QString normalized = smartRawContentsLF.trimmed();
  if (normalized.isEmpty()) {
    return diskMeasurements;
  }

  const QStringList lines = normalized.split('\n');
  if (lines.isEmpty()) {
    return diskMeasurements;
  }

  // 第一行是表头，跳过
  // HDD 正则匹配一行：ID Cur Wor Thr 6位十六进制Raw 剩下全部是Attribute Name
  // 示例： 01 _82 _64 _44 000008FD2E90 Read Error Rate
  // SDD 正则匹配一行：ID RawValues(6) Attribute Name
  // 示例： 01 000000000000 Critical Warning

  const QString headerLine = lines[0].trimmed();
  bool isNvmeStyle = headerLine.contains(QLatin1String("ID RawValues(6) Attribute Name"));
  bool isAtaStyle = headerLine.contains(QLatin1String("ID Cur Wor Thr RawValues(6)"));

  if (!isNvmeStyle && !isAtaStyle) {
    qDebug("Table header mismatch[%s]", qPrintable(headerLine));
    return diskMeasurements;
  }

  for (int idx = 1; idx < lines.size(); ++idx) {
    QString line = lines[idx].trimmed();
    if (line.isEmpty()) {
      continue;
    }

    QRegularExpressionMatch m;
    int current = 0;
    int worst = 0;
    int threshold = 0;
    QString gname;
    QString grawhex;
    QString gid;

    if (isAtaStyle) {
      m = s_smartPatternHDD.match(line);
      if (!m.hasMatch()) {
        qDebug("ATA line[%d]:[%s] not match", idx, qPrintable(line));
        continue;
      }
      gid = m.captured("id");
      QString gcur = m.captured("cur").remove('_');
      QString gwor = m.captured("wor").remove('_');
      QString gthr = m.captured("thr").remove('_');
      grawhex = m.captured("raw_hex");
      gname = m.captured("attr_name");

      bool ok;
      current = gcur.toInt(&ok);
      worst = gwor.toInt(&ok);
      threshold = gthr.toInt(&ok);
    } else if (isNvmeStyle) {
      m = s_smartPatternSSD.match(line);
      if (!m.hasMatch()) {
        qDebug("NVMe line[%d]:[%s] not match", idx, qPrintable(line));
        continue;
      }
      gid = m.captured("id");
      grawhex = m.captured("raw_hex");
      gname = m.captured("attr_name");
      // NVMe 原生没有 Cur/Wor/Thr，保持 0 占位
      current = 0;
      worst = 0;
      threshold = 0;
    }

    bool ok;
    int id = gid.toInt(&ok, 16);
    qint64 rawValue = grawhex.toLongLong(&ok, 16);

    SmartMeasurement meas{id, current, worst, threshold, rawValue};
    diskMeasurements[gname] = meas;
  }

  return diskMeasurements;
}

bool ParseSerialNumberAndHealthStatus(const QStringList& lines, int i,
                                      QString& serialNumber, int& healthStatusValue, int& endIndexGeneralDiskInfoBlock) {
  endIndexGeneralDiskInfoBlock = lines.indexOf("", i);
  if (endIndexGeneralDiskInfoBlock == -1) {
    LOG_W("No empty line find after disk general info block[%d]", i);
    return false;
  }
  const QString generalDiskInfo = lines.mid(i, endIndexGeneralDiskInfoBlock - i).join('\n');
  int serialNumberStartIndex = generalDiskInfo.indexOf("Serial Number : ", Qt::CaseInsensitive);
  if (serialNumberStartIndex == -1) {
    LOG_W("No serial number find in disk general info block[%s]", qPrintable(generalDiskInfo));
    return false;
  }
  serialNumberStartIndex += sizeof("Serial Number : ") - 1;
  const int serialNumberEndIndex = generalDiskInfo.indexOf('\n', serialNumberStartIndex);
  if (serialNumberEndIndex == -1) {
    LOG_W("No newline find after Serial Number : [%s]", qPrintable(generalDiskInfo));
    return false;
  }
  serialNumber = generalDiskInfo.mid(serialNumberStartIndex, serialNumberEndIndex - serialNumberStartIndex);
  int healthStatusStartIndex = generalDiskInfo.indexOf("Health Status : ", Qt::CaseInsensitive);
  if (healthStatusStartIndex == -1) {
    LOG_W("No health status find in disk general info block[%s]", qPrintable(generalDiskInfo));
    return false;
  }
  healthStatusStartIndex += sizeof("Health Status : ") - 1;
  int healthStatusPerLeftBraceStartIndex = generalDiskInfo.indexOf('(', healthStatusStartIndex);
  healthStatusValue = 100;
  if (healthStatusPerLeftBraceStartIndex != -1) {
    // 没有左括号时视为100
    int healthStatusPerNumberStart = healthStatusPerLeftBraceStartIndex + 1;
    int healthStatusPerNumberEnd = generalDiskInfo.indexOf(" %)", healthStatusPerNumberStart);
    if (healthStatusPerNumberEnd != -1) {
      bool isNumber{false};
      QString numberStr = generalDiskInfo.mid(healthStatusPerNumberStart, healthStatusPerNumberEnd - healthStatusPerNumberStart);
      healthStatusValue = numberStr.toInt(&isNumber);
      if (!isNumber) {
        LOG_W("Health status[%s] not a number", qPrintable(numberStr));
        return false;
      }
    } else {
      LOG_W("No percentage mark find in after left brace[%d]", healthStatusPerNumberStart);
      return false;
    }
  }
  return true;
}

Time2DiskInfoMapValue CrystalDiskInfoOutputAnalyzer::AnalyzeAFileContents(const QString &rawContentsLFSeperated) {
  /*
   * 1个输入rawContentsLFSeperated, 里面可能有多个Disk
     提取Date 信息, 转成int时间
     提取 Serial Number, 通用信息
     解析每一个 -- S.M.A.R.T. -------------------------------------------------------------- 下方信息作为 SmartMeasurement 结构体的构造函数入参
   */
  const QString content = rawContentsLFSeperated.trimmed();
  const QStringList lines = content.split('\n', Qt::KeepEmptyParts);

  qint64 timestamp{-1};
  for (const QString &line : lines) {
    const QRegularExpressionMatch m_date = s_datePat.match(line);
    if (m_date.hasMatch()) {
      QString dtStr = m_date.captured(1);
      QDateTime dt = QDateTime::fromString(dtStr, "yyyy/MM/dd H:m:s");
      // dt.setTimeSpec(Qt::LocalTime); // 考虑跨时区统一到+0区
      timestamp = dt.toMSecsSinceEpoch(); // 毫秒秒级别
      break;
    }
  }
  if (timestamp < 0) {
    qDebug("Parse timestamp failed");
    return {};
  }

  // 2. 分割每个磁盘块： 以 `(05) ST18000NM000J-2TV103` 这种行, 且上下各自一行都只有'-'字符, 作为磁盘起始标记
  /*
----------------------------------------------------------------------------
 (06) WDC  WUH721818ALE6L4
----------------------------------------------------------------------------
   */
  SerialNumber2Property ret;

  int i = 0;
  const int total = lines.size();
  while (i < total) {
    if (!isLineDiskStart(lines, i)) {
      ++i;
      continue;
    }
    // 找到了一个新磁盘块, 开始行=当前行+2
    i += 2;

    // 解析通用信息块中的序列号和健康度
    QString serialNumber;
    int healthStatusValue{100};
    int endIndexGeneralDiskInfoBlock{i};
    if (!ParseSerialNumberAndHealthStatus(lines, i, serialNumber, healthStatusValue, endIndexGeneralDiskInfoBlock)) {
      break;
    }

    i = endIndexGeneralDiskInfoBlock + 1;
    if (!s_smartHeaderPat.match(lines[i]).hasMatch()) {
      LOG_W("No smart seperated line find");
      break;
    }

    ++i;
    const int smartBlockEndIndex = lines.indexOf("", i);
    if (smartBlockEndIndex == -1) {
      LOG_W("No new line after smart block start line[%d]", i);
      break;
    }
    const QString smartText = lines.mid(i, smartBlockEndIndex - i).join('\n');

    // 解析 SMART 区块
    SmartAttribute2Values smartMap = AnalyzeSmartSection(smartText);
    smartMap["Health Status"] = SmartMeasurement{0xFF, healthStatusValue, healthStatusValue, 80, healthStatusValue};
    ret[serialNumber] = smartMap;
  }

  return {timestamp, ret};
}

int CrystalDiskInfoOutputAnalyzer::AnalyzeBatchFiles(const QStringList &rawContentsLFSeperatedList) {
  // 处理多个文件内容，返回本次增量处理的数量
  const int beforeCnt = m_diskInfoTimeVary.size();
  for (const QString &rawContents : rawContentsLFSeperatedList) {
    const Time2DiskInfoMapValue time2DisksPair = CrystalDiskInfoOutputAnalyzer::AnalyzeAFileContents(rawContents);
    m_diskInfoTimeVary[time2DisksPair.first] = time2DisksPair.second;
  }
  return m_diskInfoTimeVary.size() - beforeCnt;
}

int CrystalDiskInfoOutputAnalyzer::onRescan() {
  return AnalyzeBatchFilesUnderPath(m_workPath);
}

int CrystalDiskInfoOutputAnalyzer::AnalyzeBatchFilesUnderPath(const QString &workPath) {
  m_workPath = workPath;
  if (workPath.isEmpty() || !QFileInfo{workPath}.isDir()) {
    qDebug("Path[%s] is not an exist folder or too close to rootpath", qPrintable(workPath));
    return 0;
  }

  QStringList rawContentsLFSeperatedList;

  QDirIterator it{workPath, QStringList{"*CrystalDiskInfo*.txt"}, QDir::Filter::Files, QDirIterator::IteratorFlag::Subdirectories};
  while (it.hasNext()) {
    const QString fullPath = it.next();
    bool bReadOk{false};
    QString rawContentLF = FileTool::StringTextReader(fullPath, &bReadOk);
    if (!bReadOk) {
      LOG_W("Open file[%s] to read failed", qPrintable(fullPath));
      continue;
    }
    rawContentsLFSeperatedList.push_back(std::move(rawContentLF));
  }

  return AnalyzeBatchFiles(rawContentsLFSeperatedList);
}