#ifndef CRYSTALDISKINFOOUTPUTANALYZER_H
#define CRYSTALDISKINFOOUTPUTANALYZER_H

#include <QMap>
#include <QString>

struct Measurement {
  int id;
  int current;
  int worst;
  int threshold;
  qint64 rawValue;
  bool operator ==(const Measurement& other) const { return id == other.id && current == other.current && worst == other.worst && threshold == other.threshold && rawValue == other.rawValue; }
};

using Attribute2Values = QMap<QString, Measurement>;           // 属性名->属性数值
using SerialNumber2Property = QMap<QString, Attribute2Values>; // 序列号->属性
using Time2DiskInfoMap = QMap<qint64, SerialNumber2Property>;     // 时间戳->磁盘信息
using Time2DiskInfoMapValue = std::pair<qint64, SerialNumber2Property>;

class CrystalDiskInfoOutputAnalyzer {
public:
  int AnalyzeBatchFilesUnderPath(const QString& workPath);
  int onRescan();
  Time2DiskInfoMap m_diskInfoTimeVary;

private:
  QString m_workPath;

  int AnalyzeBatchFiles(const QStringList& rawContentsLFSeperatedList);
  static Attribute2Values AnalyzeSmartSection(const QString& smartRawContentsLF);
  static Time2DiskInfoMapValue AnalyzeAFileContents(const QString& rawContentsLFSeperated);

  static const QRegularExpression s_smartPatternHDD, s_smartPatternSSD;
  static const QRegularExpression s_datePat;
  static const QRegularExpression s_diskStartPat;
  static const QRegularExpression s_snPat;
  static const QRegularExpression s_smartHeaderPat;
};

#endif // CRYSTALDISKINFOOUTPUTANALYZER_H
