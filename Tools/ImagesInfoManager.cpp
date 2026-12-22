#include "ImagesInfoManager.h"
#include "MD5Calculator.h"
#include "TypeFiltersNS.h"
#include "PathTool.h"
#include "RedunImgFinderKey.h"
#include "Configuration.h"
#include "NotificatorMacro.h"
#include <QDirIterator>

template class SingletonManager<ImagesInfoManager, IMG_INFO_DATA_T>;

using namespace DuplicateImageMetaInfo;

QString ImagesInfoManager::GetDynRedunPath() {
  return getConfig(RedunImgFinderKey::RUND_IMG_PATH).toString();
}

ImagesInfoManager::ImagesInfoManager() {
#ifndef RUNNING_UNIT_TESTS
  InitializeImpl(GetDynRedunPath(), "");
#endif
}

void ImagesInfoManager::InitializeImpl(const QString& path, const QString& blackPath) {
  // don't save path to member here. path existence is not guaranteed
  setConfig(RedunImgFinderKey::RUND_IMG_PATH, path);
  ImgDataStruct() = ReadOutImgsInfo();
}

IMG_INFO_DATA_T ImagesInfoManager::ReadOutImgsInfo() const {
  const QString benchmarkPath = GetDynRedunPath();
  if (!QFileInfo{benchmarkPath}.isDir()) {
    LOG_W("Benchmark path[%s] not exists", qPrintable(benchmarkPath));
    return {};
  }
  IMG_INFO_DATA_T imgMgrData;
  decltype(imgMgrData.m_commonFileHash) hashSet;
  decltype(imgMgrData.m_commonFileSizeSet) sizeSet;

  int filesCnt = 0;
  QDirIterator it{benchmarkPath, TypeFiltersNS::IMAGE_TYPE_SET, QDir::Filter::Files, QDirIterator::IteratorFlag::Subdirectories};
  while (it.hasNext()) {
    const QString fileAbsPath = it.next();
    const qint64 sz = QFile{fileAbsPath}.size();
    const QByteArray& md5 = MD5Calculator::GetFileMD5(fileAbsPath);
    sizeSet.insert(sz);
    hashSet.insert(md5);
    ++filesCnt;
  }
  LOG_D("benchmarkPath[%s] sizeSet count[%d] and hashSet count[%d] from %d file(s)", //
        qPrintable(benchmarkPath),
        sizeSet.size(),
        hashSet.size(),
        filesCnt);
  imgMgrData.m_commonFileHash.swap(hashSet);
  imgMgrData.m_commonFileSizeSet.swap(sizeSet);
  return imgMgrData;
}

int ImagesInfoManager::ForceReloadImpl() {
  auto& before = ImgDataStruct();
  int beforeHashCnt = before.size();
  int beforeSzCnt = before.size();

  auto after = ReadOutImgsInfo();
  int afterHashCnt = after.size();
  int afterSzCnt = after.size();
  before.swap(after);

  const QString benchmarkPath = GetDynRedunPath();
  LOG_OK_P(benchmarkPath,
           "sizeSet count[%d->%d] and hashSet count delta[%d->%d]", //
           beforeSzCnt,
           afterSzCnt,
           beforeHashCnt,
           afterHashCnt);
  return afterSzCnt + afterHashCnt - beforeSzCnt - beforeHashCnt;
}

RedundantImagesList ImagesInfoManager::FindRedunImgs(const QString& folderPath, const bool bAlsoFindEmpty) const {
  using namespace PathTool;
  QDirIterator it{folderPath, TypeFiltersNS::IMAGE_TYPE_SET, QDir::Filter::Files, QDirIterator::IteratorFlag::Subdirectories};

  QString rel2searchItem;
  QString fileName;
  const int ROOT_PATH_N_WITH_NO_TRAILING_SLASH = folderPath.size();

  RedundantImagesList redundantImgs;
  while (it.hasNext()) {
    const QFileInfo imgFi{it.next()};
    const QString fileAbsPath = imgFi.absoluteFilePath();
    const qint64 sz = imgFi.size();
    if (bAlsoFindEmpty && sz == 0) {
      fileName = imgFi.fileName();
      rel2searchItem = GetRelPathFromRootRelName(ROOT_PATH_N_WITH_NO_TRAILING_SLASH, imgFi.filePath(), fileName.size());
      redundantImgs.append(REDUNDANT_IMG_INFO{fileName, 0, "", rel2searchItem});
      continue;
    }
    if (!ImgDataStruct().contains(sz)) {
      continue;
    }
    const QByteArray& md5 = MD5Calculator::GetFileMD5(fileAbsPath);
    if (!ImgDataStruct().contains(md5)) {
      continue;
    }
    fileName = imgFi.fileName();
    rel2searchItem = GetRelPathFromRootRelName(ROOT_PATH_N_WITH_NO_TRAILING_SLASH, imgFi.filePath(), fileName.size());
    redundantImgs.append(REDUNDANT_IMG_INFO{fileName, sz, md5, rel2searchItem});
  }
  std::sort(redundantImgs.begin(), redundantImgs.end());
  return redundantImgs;
}

RedundantImagesList ImagesInfoManager::FindDuplicateImgs(const QString& folderPath, const bool bAlsoFindEmpty) {
  using namespace PathTool;
  QDirIterator it{folderPath, TypeFiltersNS::IMAGE_TYPE_SET, QDir::Filter::Files, QDirIterator::IteratorFlag::Subdirectories};

  QString rel2searchItem;
  QString fileName;
  const int ROOT_PATH_N_WITH_NO_TRAILING_SLASH = folderPath.size();

  QMap<qint64, QStringList> sz2AbsPath;
  while (it.hasNext()) {
    const QFileInfo imgFi{it.next()};
    sz2AbsPath[imgFi.size()].push_back(imgFi.absoluteFilePath());
  }

  RedundantImagesList dupImgs;
  for (auto it = sz2AbsPath.cbegin(); it != sz2AbsPath.cend(); ++it) {
    if (it.key() == 0) {
      if (bAlsoFindEmpty) {
        for (const auto& absPath : it.value()) {
          fileName = PathTool::fileName(absPath);
          rel2searchItem = GetRelPathFromRootRelName(ROOT_PATH_N_WITH_NO_TRAILING_SLASH, absPath, fileName.size());
          dupImgs.append(REDUNDANT_IMG_INFO{fileName, 0, "", rel2searchItem});
        }
      }
      continue;
    }
    if (it.value().size() < 2) {
      continue;
    }
    QMap<QByteArray, QString> hash2FirstDuplicateFile;
    QSet<QByteArray> firstDuplicateFileMd5;
    for (const auto& absPath : it.value()) {
      const QByteArray& md5 = MD5Calculator::GetFileMD5(absPath);
      auto sameMd5It = hash2FirstDuplicateFile.find(md5);
      if (sameMd5It != hash2FirstDuplicateFile.cend()) {
        if (firstDuplicateFileMd5.find(md5) == firstDuplicateFileMd5.end()) {
          QString fileAbsPath = sameMd5It.value();
          fileName = PathTool::fileName(fileAbsPath);
          rel2searchItem = GetRelPathFromRootRelName(ROOT_PATH_N_WITH_NO_TRAILING_SLASH, fileAbsPath, fileName.size());

          dupImgs.append(REDUNDANT_IMG_INFO{fileName, QFile{fileAbsPath}.size(), md5, rel2searchItem});
          firstDuplicateFileMd5.insert(md5);
        }
        fileName = PathTool::fileName(absPath);
        rel2searchItem = GetRelPathFromRootRelName(ROOT_PATH_N_WITH_NO_TRAILING_SLASH, absPath, fileName.size());
        dupImgs.append(REDUNDANT_IMG_INFO{fileName, QFile{absPath}.size(), md5, rel2searchItem});
      } else {
        hash2FirstDuplicateFile[md5] = absPath;
      }
    }
  }
  std::sort(dupImgs.begin(), dupImgs.end());
  return dupImgs;
}
