#ifndef CRYSTALDISKINFOOUTPUTANALYZER_H
#define CRYSTALDISKINFOOUTPUTANALYZER_H

#include <QMap>
#include <QString>

struct SmartMeasurement {
  int id;
  int current;
  int worst;
  int threshold;
  qint64 rawValue;
  bool operator ==(const SmartMeasurement& other) const { return id == other.id && current == other.current && worst == other.worst && threshold == other.threshold && rawValue == other.rawValue; }
};

using SmartAttribute2Values = QMap<QString, SmartMeasurement>;               // Smart属性键值表
using SerialNumber2Property = QMap<QString, SmartAttribute2Values>;          // 序列号->Smart属性键值表
using Time2DiskInfoMapValue = std::pair<qint64, SerialNumber2Property>;
using Time2DiskInfoMap      = QMap<qint64, SerialNumber2Property>;      // 时间戳->序列号

class CrystalDiskInfoOutputAnalyzer {
public:
  int AnalyzeBatchFilesUnderPath(const QString& workPath);
  int onRescan();
  Time2DiskInfoMap m_diskInfoTimeVary;

  void MockMembers(QString&& workPath, Time2DiskInfoMap&& diskInfoSnaps) {
    m_workPath = std::move(workPath);
    m_diskInfoTimeVary = std::move(diskInfoSnaps);
  }

private:
  QString m_workPath;

  int AnalyzeBatchFiles(const QStringList& rawContentsLFSeperatedList);
  static SmartAttribute2Values AnalyzeSmartSection(const QString& smartRawContentsLF);
  static Time2DiskInfoMapValue AnalyzeAFileContents(const QString& rawContentsLFSeperated);

  static bool isLineDiskStart(const QStringList &lines, int lineNo);
  static const QRegularExpression s_smartPatternHDD, s_smartPatternSSD;
  static const QRegularExpression s_datePat;
  static const QRegularExpression s_diskStartPat;
  static const QRegularExpression s_smartHeaderPat;
};

#endif // CRYSTALDISKINFOOUTPUTANALYZER_H
