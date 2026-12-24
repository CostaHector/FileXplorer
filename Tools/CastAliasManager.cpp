#include "CastAliasManager.h"
#include "FileTool.h"
#include "Logger.h"

template class SingletonManager<CastAliasManager, TCastAliasData>;

// 生产环境下直接读特定路径下的文件初始化， 测试环境下需要自行调用InitializeImpl并传入构造好的文件路径
#ifndef RUNNING_UNIT_TESTS
#include "SystemPath.h"
CastAliasManager::CastAliasManager() {
  InitializeImpl(SystemPath::GetActorsAliasListFilePath(), "");
}
#else
CastAliasManager::CastAliasManager() = default;
#endif

void CastAliasManager::InitializeImpl(const QString& path, const QString& blackPath) {
  mLocalFilePath = path;
  CastAkaMap() = ReadOut();
}

TCastAliasData CastAliasManager::ReadOutActorNameAlias(const QString& contentsLF) {
  // secondaryName(lowercase) to primaryName
  TCastAliasData akaDict;
  for (const QString& ln: contentsLF.split('\n')) {
    if (ln.isEmpty()) {
      continue;
    }
    const QStringList names = ln.split(',');
    if (names.isEmpty()) {
      continue;
    }
    const QString primaryName = names.front().trimmed();
    for (const QString& secondaryName : names) {
      akaDict.insert(secondaryName.trimmed().toLower(), primaryName);
    }
  }
  return akaDict;
}

TCastAliasData CastAliasManager::ReadOut() const {
  return ReadOutActorNameAlias(FileTool::StringTextReader(mLocalFilePath));
}

std::pair<int, int> CastAliasManager::ForceReloadImpl() {
  const int befActorAliasNameCnt = CastAkaMap().size();
  CastAkaMap() = CastAliasManager::ReadOut();
  const int aftActorAliasNameCnt = CastAkaMap().size();
  LOG_D("Actor alias count %d->%d", befActorAliasNameCnt, aftActorAliasNameCnt);
  return std::make_pair(aftActorAliasNameCnt - befActorAliasNameCnt, 0);
}
