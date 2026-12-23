#ifndef IMAGESINFOMANAGER_H
#define IMAGESINFOMANAGER_H
#include <QSet>
#include <QString>
#include "SingletonManager.h"
#include "DuplicateImagesHelper.h"

struct TImgInfoData {
  int countHash() const { return m_commonFileHash.size(); }
  int countSize() const { return m_commonFileSizeSet.size(); }
  int size() const { return countHash() + countSize(); }
  void swap(TImgInfoData& rhs) {
    m_commonFileHash.swap(rhs.m_commonFileHash);
    m_commonFileSizeSet.swap(rhs.m_commonFileSizeSet);
  }
  void clear() {
    m_commonFileHash.clear();
    m_commonFileSizeSet.clear();
  }

  bool contains(const QByteArray& hash) const { return m_commonFileHash.contains(hash); }
  void insert(const QByteArray& hash) { m_commonFileHash.insert(hash); }
  QSet<QByteArray> m_commonFileHash;

  bool contains(const qint64& sz) const { return m_commonFileSizeSet.contains(sz); }
  void insert(const qint64& sz) { m_commonFileSizeSet.insert(sz); }
  QSet<qint64> m_commonFileSizeSet;
};

class ImagesInfoManager;
extern template class SingletonManager<ImagesInfoManager, TImgInfoData>;

class ImagesInfoManager final : public SingletonManager<ImagesInfoManager, TImgInfoData> {
 public:
  friend class SingletonManager<ImagesInfoManager, TImgInfoData>;
  TImgInfoData& ImgDataStruct() { return data(); }
  const TImgInfoData& ImgDataStruct() const { return data(); }

  TImgInfoData ReadOutImgsInfo() const;
  std::pair<int, int> ForceReloadImpl();

  static QString GetDynRedunPath();

  // only used in decide by Benchmark library
  DuplicateImageMetaInfo::RedundantImagesList FindRedunImgs(const QString& folderPath, const bool bAlsoFindEmpty = true) const;
  // only used in decide by MD5
  static DuplicateImageMetaInfo::RedundantImagesList FindDuplicateImgs(const QString& folderPath, const bool bAlsoFindEmpty = true);

 private:
  ImagesInfoManager();
  ImagesInfoManager(const ImagesInfoManager& rhs) noexcept = delete;
  void InitializeImpl(const QString& path, const QString& /*blackPath*/="");
};

#endif  // IMAGESINFOMANAGER_H
