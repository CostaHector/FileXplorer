#ifndef STUDIOSMANAGER_H
#define STUDIOSMANAGER_H

#include <QHash>
#include <QSet>
#include <QString>
#include "SingletonManager.h"

// coarse studio name -> std studio name
// warner bros. => WarnerBros.
// warnerbros. => WarnerBros.
using TNameConverterTbl = QHash<QString, QString>;
using TNameAllowMononymSet = QSet<QString>;
class StudiosManager;
struct TVendorInfoData {
  TVendorInfoData() = default;
  TVendorInfoData(TNameConverterTbl&& _nameConverterTbl, TNameAllowMononymSet&& _nameAllowMononymSet) :
    nameConverterTbl{std::move(_nameConverterTbl)}, nameAllowMononymSet{std::move(_nameAllowMononymSet)} {
    QStringList stdNameLst = nameConverterTbl.values();
    stdNameSet += TNameAllowMononymSet{stdNameLst.begin(), stdNameLst.end()};
  }
  int countNameConvert() const { return nameConverterTbl.size(); }
  int countNameAllowMononym() const { return nameAllowMononymSet.size(); }
  int size() const { return countNameConvert() + stdNameSet.size() + countNameAllowMononym(); }
  void swap(TVendorInfoData& rhs) {
    nameConverterTbl.swap(rhs.nameConverterTbl);
    stdNameSet.swap(rhs.stdNameSet);
    nameAllowMononymSet.swap(rhs.nameAllowMononymSet);
  }
  void clear() {
    nameConverterTbl.clear();
    stdNameSet.clear();
    nameAllowMononymSet.clear();
  }
  bool operator==(const TVendorInfoData& rhs) const {
    return nameConverterTbl == rhs.nameConverterTbl && stdNameSet == rhs.stdNameSet && nameAllowMononymSet == rhs.nameAllowMononymSet;
  }

  TNameConverterTbl nameConverterTbl;
  TNameAllowMononymSet stdNameSet;
  TNameAllowMononymSet nameAllowMononymSet;
};

extern template class SingletonManager<StudiosManager, TVendorInfoData>;

class StudiosManager final : public SingletonManager<StudiosManager, TVendorInfoData> {
public:
  friend class SingletonManager<StudiosManager, TVendorInfoData>;

  TVendorInfoData& ProStudioMap() { return data(); }
  const TVendorInfoData& ProStudioMap() const { return data(); }

  std::pair<int, int> ForceReloadImpl();

  int StudioIncrement(TNameConverterTbl& increments, const QString& stdStudioName);
  int WriteIntoLocalDictionaryFiles(const TNameConverterTbl& increments) const;

  QString ProductionStudioFilterOut(const QString& words) const;
  QSet<QString> GetCoarseStudioNames(QString standardPs) const;

  QString operator()(const QString& sentence, std::pair<int, int>& vendorRange) const;  // from a file name
  QString operator[](const QString& nm) const {       // name standardlize not change sequence
    return ProStudioMap().nameConverterTbl.value(nm.toLower(), nm);
  }
  bool isStudioAlloweMononymActor(const QString& studioName) const;

  static constexpr int MAX_WORDS_IN_A_VENDOR = 4;
private:
  StudiosManager();  // valid localFilePath only used in llt
  StudiosManager(const StudiosManager& rhs) noexcept = delete;
  void InitializeImpl(const QString& path, const QString& mononymWordPath="");
  TVendorInfoData ReadOut() const;
  static TNameConverterTbl ReadOutVendorNameConvert(const QString& contentsLF);
  static TNameAllowMononymSet ReadOutVendorNameAllowMononymActor(const QString& contentsLF);
  QString DeductVendorInSpecialSection(const QString& sentence, std::pair<int, int>& vendorRange) const;
  QString DeductVendorFallback(const QString& sentence, int minWords, int maxWords, std::pair<int, int>& vendorRange) const;

  QString mLocalFilePath, mLocalMononymFilePath;
};
#endif  // STUDIOSMANAGER_H
