#ifndef CASTALIASMANAGER_H
#define CASTALIASMANAGER_H

#include <QHash>
#include <QString>

#include "SingletonManager.h"
using TCastAliasData = QHash<QString, QString>;
class CastAliasManager;
extern template class SingletonManager<CastAliasManager, TCastAliasData>;

class CastAliasManager final : public SingletonManager<CastAliasManager, TCastAliasData> {
 public:
  friend class SingletonManager<CastAliasManager, TCastAliasData>;
  TCastAliasData& CastAkaMap() { return data(); }
  const TCastAliasData& CastAkaMap() const { return data(); }
  std::pair<int, int> ForceReloadImpl();

 private:
  CastAliasManager();
  CastAliasManager(const CastAliasManager& rhs) noexcept = delete;
  void InitializeImpl(const QString& path, const QString& blackPath="");
  TCastAliasData ReadOut() const;
  static TCastAliasData ReadOutActorNameAlias(const QString& contentsLF);

  QString mLocalFilePath;
};

#endif  // CASTALIASMANAGER_H
