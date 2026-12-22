#include "CastAkasManager.h"

#include "Logger.h"
#include <QTextStream>
#include <QRegularExpression>
#include <QFile>

template class SingletonManager<CastAkasManager, CAST_AKA_MGR_DATA_T>;

// 生产环境下直接读特定路径下的文件初始化， 测试环境下需要自行调用InitializeImpl并传入构造好的文件路径
#ifndef RUNNING_UNIT_TESTS
#include "SystemPath.h"
CastAkasManager::CastAkasManager() {
  InitializeImpl(SystemPath::GetActorsAliasListFilePath(), "");
}
#else
CastAkasManager::CastAkasManager() = default;
#endif

void CastAkasManager::InitializeImpl(const QString& path, const QString& blackPath) {
  mLocalFilePath = path;
  CastAkaMap() = ReadOutCastAkas();
}

QHash<QString, QString> CastAkasManager::ReadOutCastAkas() const {
  QFile file{mLocalFilePath};
  if (!file.open(QIODevice::ReadOnly | QIODevice::Text)) {
    LOG_D("File not found: %s.", qPrintable(file.fileName()));
    return {};
  }

  // secondaryName(lowercase) to primaryName
  QHash<QString, QString> akaDict;
  QTextStream stream(&file);
  stream.setCodec("UTF-8");
  while (!stream.atEnd()) {
    const QStringList names = stream.readLine().split(',');
    if (names.isEmpty()) {
      continue;
    }
    const QString primaryName = names.front().trimmed();
    for (const QString& secondaryName : names) {
      akaDict.insert(secondaryName.trimmed().toLower(), primaryName);
    }
  }
  file.close();
  LOG_D("%d aka name(s) read out", akaDict.size());
  return akaDict;
}

int CastAkasManager::ForceReloadImpl() {
  int beforeAkaNameCnt = CastAkaMap().size();
  CAST_AKA_MGR_DATA_T tmp = CastAkasManager::ReadOutCastAkas();
  CastAkaMap().swap(tmp);
  int afterAkaNameCnt = CastAkaMap().size();
  LOG_D("%d aka names added/removed", afterAkaNameCnt - beforeAkaNameCnt);
  return afterAkaNameCnt - beforeAkaNameCnt;
}
