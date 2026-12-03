#include "CrystalDiskInfoOutputAnalyzer.h"
#include "FileTool.h"
#include "Logger.h"
#include <QDateTime>
#include <QDir>
#include <QDirIterator>
#include <QFile>
#include <QIODevice>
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
const QRegularExpression CrystalDiskInfoOutputAnalyzer::s_datePat{R"(^\s*Date\s*:\s*(\d{4}/\d{2}/\d{2}\s+\d{2}:\d{2}:\d{2}))"};
const QRegularExpression CrystalDiskInfoOutputAnalyzer::s_diskStartPat{R"(^\s*\(\d+\)\s+.+)"};
const QRegularExpression CrystalDiskInfoOutputAnalyzer::s_snPat{R"(^\s*Serial Number\s*:\s*(\S+))"};
const QRegularExpression CrystalDiskInfoOutputAnalyzer::s_smartHeaderPat{R"(^\s*-- S\.M\.A\.R\.T\. --------------------------------------------------------------)"};

// 解析单个 -- S.M.A.R.T. 块, 支持SSD和HDD
Attribute2Values CrystalDiskInfoOutputAnalyzer::AnalyzeSmartSection(const QString &smartRawContentsLF) {
  Attribute2Values diskMeasurements;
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

    Measurement meas{id, current, worst, threshold, rawValue};
    diskMeasurements[gname] = meas;
  }

  return diskMeasurements;
}

Time2DiskInfoMapValue CrystalDiskInfoOutputAnalyzer::AnalyzeAFileContents(const QString &rawContentsLFSeperated) {
  /*
   * 1个输入rawContentsLFSeperated, 里面可能有多个Disk
     提取Date 信息, 转成int时间
     提取 Serial Number
     解析每一个 -- S.M.A.R.T. -------------------------------------------------------------- 下方信息作为 Measurement 结构体的构造函数入参
   */
  const QString content = rawContentsLFSeperated.trimmed();
  const QStringList lines = content.split('\n');

  qint64 timestamp{-1};
  for (const QString &line : lines) {
    const QRegularExpressionMatch m_date = s_datePat.match(line);
    if (m_date.hasMatch()) {
      QString dtStr = m_date.captured(1);
      QDateTime dt = QDateTime::fromString(dtStr, "yyyy/MM/dd HH:mm:ss");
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
  const auto isLineDiskStart = [](const QStringList &lines, int lineNo) -> bool {
    bool bInputValid{lines.size() >= 3 && 1 <= lineNo && lineNo <= lines.size() - 1};
    if (!bInputValid) {
      return false;
    }
    return s_diskStartPat.match(lines[lineNo]).hasMatch()              //
           && lines[lineNo - 1].count('-') == lines[lineNo - 1].size() //
           && lines[lineNo + 1].count('-') == lines[lineNo + 1].size();
  };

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

    QString sn;
    QStringList smartBlockLines;
    bool inSmart = false;

    while (i < total) {
      // 遇到下一个磁盘起始标记，终止当前磁盘
      if (isLineDiskStart(lines, i)) {
        break;
      }

      const QString &subline = lines[i];
      const QRegularExpressionMatch m_sn = s_snPat.match(subline);
      if (m_sn.hasMatch()) {
        sn = m_sn.captured(1);
      }

      // 命中 SMART 分隔线，开始收集 SMART 内容
      if (s_smartHeaderPat.match(subline).hasMatch()) {
        inSmart = true;
        ++i;
        continue;
      }

      // SMART 收集阶段，直到空行
      if (inSmart) {
        if (subline.isEmpty()) {
          inSmart = false;
          break;
        }
        smartBlockLines << subline;
      }
      ++i;
    }

    // 解析 SMART 区块
    if (!sn.isEmpty() && !smartBlockLines.isEmpty()) {
      QString smartText = smartBlockLines.join('\n');
      Attribute2Values smartMap = AnalyzeSmartSection(smartText);
      ret[sn] = smartMap;
    }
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