#ifndef CASTBASEDB_H
#define CASTBASEDB_H

#include "DbManager.h"

class CastBaseDb : public DbManager {
 public:
  typedef QMap<QString, std::pair<QString, QStringList>> TCast2OriImgs;

  using DbManager::DbManager;

  int ReadFromImageHost(const QString& imgsHostPath);
  struct stCastNeedInsert {
    QString freqUsedName;
    QString aliasNamesCSV;
    QString ori;
    bool operator==(const stCastNeedInsert& rhs) const {
      return freqUsedName == rhs.freqUsedName && aliasNamesCSV == rhs.aliasNamesCSV && ori == rhs.ori;
    }
  };
  int AppendCastFromMultiLineInput(const QString& perfsText);
  int LoadFromPsonFile(const QString& imgsHostPath);

  static const QString CREATE_PERF_TABLE_TEMPLATE;
  static QString GetImgsFieldNewValue(const QString& oriFullPath, const QString& actorName);

private:
  static QList<CastBaseDb::stCastNeedInsert> ParseFreqName2AkaNameList(const QString& perfsText);
  static TCast2OriImgs FromFileSystemStructure(const QString& imgsHostPath);
};

#endif  // CASTBASEDB_H
