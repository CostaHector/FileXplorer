#include "SceneInfo.h"
#include "PathTool.h"
#include "TypeFiltersNS.h"
#include "SceneKey.h"
#include "Configuration.h"
#include "Logger.h"

#include <QFileInfo>
#include <QFile>
#include <QDirIterator>
#include <QSaveFile>
#include <QVariantHash>

constexpr int SceneInfo::SORT_COLUMN;
constexpr SceneInfo::Role SceneInfo::DEF_SORT_ROLE;

constexpr quint32 SceneInfo::MAGIC_NUMBER;  // "LMSC" = "Local Media Scene Cache"
constexpr quint16 SceneInfo::CURRENT_VERSION;
constexpr quint16 SceneInfo::MIN_SUPPORTED_VERSION;

SceneInfo SceneInfo::fromJsonVariantHash(const QVariantHash& varHash, const QString& _jsonFileName) {
  return SceneInfo {
      varHash.value("Name", "").toString(),        //
      varHash.value("ImgName", "").toStringList(), //
      varHash.value("VidName", "").toString(),     //
      varHash.value("Size", 0).toLongLong(),       //
      varHash.value("Duration", 0).toInt(),        //
      varHash.value("Rate", 0).toInt(),            //
      _jsonFileName
  };
}

QString SceneInfo::GetSceneFullPathStatic(const QString& folderPath) {
  return PathTool::Path2Join(folderPath, PathTool::fileName(folderPath) + ".scn");
}

QString SceneInfo::GetSceneFullPath(const QString& rootPath) const {
  QString folderPath = GetAbsolutePath(rootPath);
  if (folderPath.isEmpty() || folderPath.back() != "/") {
    LOG_W("Scene folder path[%s] invalid", qPrintable(folderPath));
    return "";
  }
  folderPath.chop(1);
  return GetSceneFullPathStatic(folderPath);
}

QString SceneInfo::GetAbsolutePath(const QString& rootPath) const {
  return rootPath + rel2scn;
}

QString SceneInfo::GetRel2Name() const {
  return rel2scn + name;
}

QString SceneInfo::GetThumbnailImageAbsPath(const QString& rootPath) const {
  return PathTool::GetAbsFilePathFromRootRelName(rootPath, rel2scn, name + PathTool::THUMBNAIL_IMAGE_SUFFIX);
}

QString SceneInfo::GetFirstImageAbsPath(const QString& rootPath) const {
  return GetImageAtIndex(rootPath, 0);
}

QString SceneInfo::GetImageAtIndex(const QString& rootPath, int i) const {
  if (i < 0 || i >= imgs.size()) {
    return "";
  }
  return PathTool::GetAbsFilePathFromRootRelName(rootPath, rel2scn, imgs[i]);
}

QStringList SceneInfo::GetImagesAbsPathList(const QString& rootPath) const {
  QStringList imgsAbsPathList;
  imgsAbsPathList.reserve(imgs.size());
  for (const QString& imgName : imgs) {
    imgsAbsPathList.append(PathTool::GetAbsFilePathFromRootRelName(rootPath, rel2scn, imgName));
  }
  return imgsAbsPathList;
}

QString SceneInfo::GetVideoFullPath(const QString& rootPath) const {
  if (vidName.isEmpty()) {
    return "";
  }
  return PathTool::GetAbsFilePathFromRootRelName(rootPath, rel2scn, vidName);
}

QStringList GetVideosListUnderPath(const QString& path) {
  QDir subDir{path, "", QDir::SortFlag::Name, QDir::Filter::Files};
  subDir.setNameFilters(TypeFiltersNS::VIDEO_TYPE_SET);
  QStringList vids;
  for (const QFileInfo& vidInfo : subDir.entryInfoList()) {
    if (vidInfo.size() < 10 * 1024 * 1024) {  // 10MiB
      continue;
    }
    vids.push_back(vidInfo.filePath());
  }
  return vids;
}

QStringList SceneInfo::GetVideosFullPathWithFallback(const QString& rootPath) const {
  QString vid = GetVideoFullPath(rootPath);
  if (!vid.isEmpty()) {
    return {vid};
  }

  QStringList vids;
  const QString dvdPath = PathTool::GetAbsFilePathFromRootRelName(rootPath, rel2scn, "VIDEO_TS");
  const QString videosPath = PathTool::GetAbsFilePathFromRootRelName(rootPath, rel2scn, "Videos");
  const QString vidsPath = PathTool::GetAbsFilePathFromRootRelName(rootPath, rel2scn, "Vids");
  if (QFileInfo(dvdPath).isDir()) {
    vids += GetVideosListUnderPath(dvdPath);
    return vids;
  } else if (QFileInfo(videosPath).isDir()) {
    vids += GetVideosListUnderPath(videosPath);
    return vids;
  } else if (QFileInfo(vidsPath).isDir()) {
    vids += GetVideosListUnderPath(vidsPath);
    return vids;
  }
  return vids;
}

QString SceneInfo::GetJsonAbsPath(const QString& rootPath) const {
  return PathTool::GetAbsFilePathFromRootRelName(rootPath, rel2scn, jsonFileName);
}

SceneInfo::CompareFunc SceneInfo::getCompareFunc(SceneInfo::Role dim) {
  switch (dim) {
    case SceneInfo::Role::REL_PATH_ROLE:
      return &SceneInfo::less;
    case SceneInfo::Role::VID_SIZE_ROLE:
      return &SceneInfo::lessThanVidSize;
    case SceneInfo::Role::DURATION_ROLE:
      return &SceneInfo::lessThanDuration;
    case SceneInfo::Role::RATE_ROLE:
      return &SceneInfo::lessThanRate;
    default:
      LOG_D("Sort Role[%d] not support", dim);
      return &SceneInfo::lessThanName;
  }
}

bool SceneInfo::operator<(const SceneInfo& other) const {
  return rel2scn != other.rel2scn ? rel2scn < other.rel2scn : name < other.name;
}

bool SceneInfo::operator==(const SceneInfo& rhs) const {
  return rel2scn == rhs.rel2scn && name == rhs.name && imgs == rhs.imgs && vidName == rhs.vidName && vidSize == rhs.vidSize && duration == rhs.duration && rate == rhs.rate;
}

bool SceneInfo::less(const SceneInfo& self, const SceneInfo& other) {
  return self < other;
}

bool SceneInfo::lessThanName(const SceneInfo& self, const SceneInfo& other) {
  return self.name < other.name;
}

bool SceneInfo::lessThanVidSize(const SceneInfo& self, const SceneInfo& other) {
  return self.vidSize < other.vidSize;
}

bool SceneInfo::lessThanDuration(const SceneInfo& self, const SceneInfo& other) {
  return self.duration < other.duration;
}

bool SceneInfo::lessThanRate(const SceneInfo& self, const SceneInfo& other) {
  return self.rate < other.rate;
}

bool SceneInfo::GetNameFromStream(QDataStream& stream) {
  stream >> name;
  return stream.status() == QDataStream::Ok;
}
bool SceneInfo::DeviateStreamFromNameToRateAndOverrideRate(QDataStream& stream, int newRate) {
  stream >> imgs >> vidName >> vidSize >> duration;
  if (stream.status() != QDataStream::Ok) {
    LOG_W("Deviate pointer from name to rate failed");
    return false;
  }
  stream << newRate;
  return stream.status() == QDataStream::Ok;
}

SceneInfo::Role SceneInfo::GetInitialSortRole() {
  const int role{getConfig(SceneKey::SORT_BY_ROLE).toInt()};
  if (role < DEF_BEGIN_ROLE || role > INVALID_BUTT_ROLE) {
    return DEF_BEGIN_ROLE;
  }
  return static_cast<SceneInfo::Role>(role);
}

void SceneInfo::SaveInitialSortRole(Role sortRole) {
  // never use setConfig in static object destructor
  setConfig(SceneKey::SORT_BY_ROLE, (int)sortRole);
}

bool SceneInfo::GetInitialSortOrderReverse() {
  return getConfig(SceneKey::SORT_ORDER_REVERSE).toBool();
}

void SceneInfo::SaveSortOrderReverse(bool bReverse) {
  setConfig(SceneKey::SORT_ORDER_REVERSE, bReverse);
}

bool SceneInfo::GetInitialDisableImageDecoration() {
  return getConfig(SceneKey::DISABLE_IMAGE_DECORATION).toBool();
}

void SceneInfo::SaveDisableImageDecoration(bool bDisable) {
  setConfig(SceneKey::DISABLE_IMAGE_DECORATION, bDisable);
}

bool SceneInfo::GetIncludeScnInSubdirectories() {
  return getConfig(SceneKey::INCLUDEING_SCN_IN_SUBDIRECTORIES).toBool();
}

void SceneInfo::SaveIncludeScnInSubdirectories(bool bIncludeScnInSubdirectory) {
  setConfig(SceneKey::INCLUDEING_SCN_IN_SUBDIRECTORIES, bIncludeScnInSubdirectory);
}

namespace SceneHelper {
SceneInfoList GetScnsLstFromPath(const QString& path, bool bSubdirectories) {
  if (!QFileInfo(path).isDir()) {
    LOG_D("path[%s] is not a directory", qPrintable(path));
    return {};
  }
  const int PATH_N = path.size();

  SceneInfoList scnTotals;
  int scnFilesCnt = 0;
  const QDirIterator::IteratorFlag iteratorFlag{bSubdirectories ? QDirIterator::IteratorFlag::Subdirectories : QDirIterator::IteratorFlag::NoIteratorFlags};
  QDirIterator jsonIt(path, {"*.scn"}, QDir::Filter::Files, iteratorFlag);
  while (jsonIt.hasNext()) {
    const QString& scnFullPath{jsonIt.next()};
    const QString& rel2JsonFile = PathTool::GetRelPathFromRootRelName(PATH_N, scnFullPath);
    scnTotals += ParseAScnFile(scnFullPath, rel2JsonFile);
    ++scnFilesCnt;
  }
  std::sort(scnTotals.begin(), scnTotals.end());
  LOG_D("total %d scenes get from %d *.scn file(s)", scnTotals.size(), scnFilesCnt);
  return scnTotals;
}

SceneInfoList ParseAScnFile(const QString& scnFileFullPath, const QString& rel) {
  QFile scnFi{scnFileFullPath};
  if (!scnFi.exists()) {
    LOG_D("scn file[%s] not exist", qPrintable(scnFileFullPath));
    return {};
  }
  if (!scnFi.open(QIODevice::ReadOnly)) {
    LOG_C("Open scn file[%s] to read failed", qPrintable(scnFi.fileName()));
    return {};
  }

  QDataStream stream(&scnFi);
  stream.setVersion(QDataStream::Qt_5_15);

  // 检查文件头
  auto magicNumberInFileHeader = SceneInfo::MAGIC_NUMBER;
  stream >> magicNumberInFileHeader;
  if (magicNumberInFileHeader != SceneInfo::MAGIC_NUMBER) {
    LOG_W("Invalid file format or corrupted file[%s]", qPrintable(scnFileFullPath));
    return {};
  }

  auto fileVersion = SceneInfo::MIN_SUPPORTED_VERSION;
  stream >> fileVersion;
  if (fileVersion < SceneInfo::MIN_SUPPORTED_VERSION) {
    LOG_W("Unsupported file version[%d] at least[%d] needed in file[%s]", fileVersion, SceneInfo::MIN_SUPPORTED_VERSION, qPrintable(scnFileFullPath));
    return {};
  }

  int scenesCount{0};
  stream >> scenesCount;

  if (scenesCount == 0) {
    return {};
  }

  SceneInfoList scenesList;
  scenesList.reserve(scenesCount);

  for (int i = 0; i < scenesCount && !stream.atEnd(); ++i) {
    SceneInfo scene;
    stream >> scene;
    scene.InitRel2Scn(rel);

    if (stream.status() != QDataStream::Ok) {
      LOG_W("Error reading scene data at index %d from file[%s], status:%d", i, qPrintable(scnFileFullPath), stream.status());
      break;
    }

    scenesList.append(scene);
  }

  scnFi.close();
  LOG_D("Read %d scenes out from file[%s] succeed", scenesList.size(), qPrintable(scnFileFullPath));
  return scenesList;
}

bool SaveScenesListToBinaryFile(const QString& scnAbsFilePath, const SceneInfoList& scenes) {
  QSaveFile saveFi(scnAbsFilePath);  // QSaveFile提供原子写入
  if (!saveFi.open(QIODevice::WriteOnly)) {
    LOG_W("Open file[%s] for writing failed: %s", qPrintable(scnAbsFilePath), qPrintable(saveFi.errorString()));
    return false;
  }
  QDataStream iStream{&saveFi};
  iStream.setVersion(QDataStream::Qt_5_15);  // 设置版本保证兼容性
  // 写入文件头：魔数和版本
  iStream << SceneInfo::MAGIC_NUMBER;     // "LMSC" magic
  iStream << SceneInfo::CURRENT_VERSION;  //
  // 写入记录数量
  iStream << (SceneInfo::ELEMENT_COUNT_TYPE)scenes.size();
  for (const SceneInfo& scene : scenes) {
    iStream << scene;
  }

  if (iStream.status() != QDataStream::Status::Ok) {
    LOG_W("DataStream Status[%d] invalid", iStream.status());
    return false;
  }

  if (!saveFi.commit()) {
    LOG_W("Commit file[%s] failed: %s", qPrintable(scnAbsFilePath), qPrintable(saveFi.errorString()));
    return false;
  }
  return true;
}

bool UpdateNameWithNewRate(const QString& scnFilePath, const QString& specifiedName, int newRate) {
  QFile file{scnFilePath};
  if (!file.open(QIODevice::ReadWrite)) {
    LOG_D("cannot open file for ReadWrite. %s", qPrintable(file.errorString()));
    return false;
  }

  QDataStream stream(&file);
  stream.setVersion(QDataStream::Qt_5_15);

  // 读取文件头
  auto magic = SceneInfo::MAGIC_NUMBER;
  auto version = SceneInfo::CURRENT_VERSION;
  SceneInfo::ELEMENT_COUNT_TYPE recordCount;

  stream >> magic >> version >> recordCount;

  if (magic != SceneInfo::MAGIC_NUMBER) {
    file.close();
    LOG_W("magic[%d] not match", magic);
    return false;
  }

  if (version < SceneInfo::MIN_SUPPORTED_VERSION) {
    file.close();
    LOG_W("version[%d] too low", version);
    return false;
  }

  SceneInfo temp;
  for (int i = 0; i < recordCount; ++i) {
    const qint64 recordStart = file.pos();
    if (!temp.GetNameFromStream(stream)) {
      LOG_W("Read name of element:%d failed", i);
      break;
    }

    if (temp.name != specifiedName) {  // 不匹配，跳过整个记录
      file.seek(recordStart);          // 回到记录开始位置
      stream >> temp;                  // 读取并丢弃整个记录
      continue;
    }

    // 找到匹配记录，现在需要跳过imgs, vidName, vidSize, duration 字段到达rate字段, 写入新值
    bool reWrite = temp.DeviateStreamFromNameToRateAndOverrideRate(stream, newRate);
    file.close();
    if (!reWrite) {
      LOG_W("Write new rate[%d] to element:%d failed", newRate, i);
      return false;
    }
    return true;
  }

  file.close();
  LOG_W("Scene Name '%s' not found", qPrintable(specifiedName));
  return false;
}

}  // namespace SceneHelper
