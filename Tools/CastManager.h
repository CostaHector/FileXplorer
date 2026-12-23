#ifndef CastManager_H
#define CastManager_H

#include <QSet>
#include <QString>
#include "SingletonManager.h"
using TCastInfoData = QSet<QString>;
class CastManager;

extern template class SingletonManager<CastManager, TCastInfoData>;

class CastManager final : public SingletonManager<CastManager, TCastInfoData> {
public:
  friend class SingletonManager<CastManager, TCastInfoData>;
  TCastInfoData& CastSet() { return data(); }
  const TCastInfoData& CastSet() const { return data(); }

  std::pair<int, int> ForceReloadImpl();

  TCastInfoData ActorIncrement(const TCastInfoData& allActors);
  int WriteIntoLocalDictionaryFiles(const TCastInfoData& increments) const;

  enum TActorNameCategory {
    INVALID = 0,
    MONONYM_DEPEND_ON_VENDOR = 0x01,
    MONONYM_NON_ASCII = 0x02,
    MONONYM_SPEICAIL_CHAR = 0x04,
    MONONYM_LONG_ENOUGH = 0x08,
    MULTI_WORD_ACCEPT = 0x10,
  };
  static constexpr int DEFAULT_ACCEPT_ACTOR_NAME = -1;

  QStringList operator()(const QString& sentence, bool bVendorAllowMononym=false, int actorNameAcceptSwitch = DEFAULT_ACCEPT_ACTOR_NAME) const;

private:
  CastManager();
  CastManager(const CastManager& rhs) noexcept = delete;

  static TActorNameCategory GetActorNameClass(const QString& actorName);
  bool IsNameAccept(const QString& actorName, bool bVendorAllowMononym, int switches) const;
  static QStringList SplitSentence(QString sentence);

  void InitializeImpl(const QString& path, const QString& /*blackPath*/="");
  TCastInfoData ReadOut() const;
  static TCastInfoData ReadOutAllActors(const QString& contentsLF);

  QString mLocalFilePath;
};

#endif  // CastManager_H
