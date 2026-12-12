#include "RelatedHelper.h"
#include "PathTool.h"
#include "ItemsPileCategory.h"
#include "TypeFiltersNS.h"
#include "Logger.h"
#include <QFile>

namespace RelatedHelper {
bool getJsonPathFromFile(QString fileAbsPath, QString& jsonPath) {
  jsonPath.clear();

  if (fileAbsPath.endsWith(PathTool::THUMBNAIL_IMAGE_SUFFIX)) {
    fileAbsPath.chop(sizeof(PathTool::THUMBNAIL_IMAGE_SUFFIX) - 1);
    fileAbsPath += ".json";
  }

  QString baseName, ext;
  std::tie(baseName, ext) = PathTool::GetBaseNameExt(fileAbsPath);
  const int choppedSize{1 + baseName.size() + ext.size()}; // 1 represent for '/' before baseName
  if (fileAbsPath.size() < choppedSize) {
    return false;
  }
  const QString dirPath{fileAbsPath.chopped(choppedSize)};

  const TypeFiltersNS::SceneComponentType fileType = TypeFiltersNS::GetTypeFromDotExtension(ext.toLower(), TypeFiltersNS::OTHER);

  bool bFindJson{false};

  QString tempJsonPath;
  switch (fileType) {
    case TypeFiltersNS::JSON: {
      tempJsonPath = fileAbsPath;
      break;
    }
    case TypeFiltersNS::VID: {
      tempJsonPath = PathTool::JoinJsonAbsFilePath(dirPath, baseName);
      break;
    }
    case TypeFiltersNS::IMG: {
      // same name.JSON
      tempJsonPath = PathTool::JoinJsonAbsFilePath(dirPath, baseName);
      if (bFindJson = QFile::exists(tempJsonPath)) {
        jsonPath.swap(tempJsonPath);
        break;
      }
      // name without number.JSON
      ChopImageTrailingNumberTimeStampTN(baseName);
      tempJsonPath = PathTool::JoinJsonAbsFilePath(dirPath, baseName);
      break;
    }
    case TypeFiltersNS::OTHER: {
      // folder -> folder/folder.json
      tempJsonPath = PathTool::JoinJsonAbsFilePath(dirPath, baseName + "/" + baseName);
      break;
    }
    default: {
      LOG_W("Unsupported file type: %s", qPrintable(fileAbsPath));
      return false;
    }
  }

  if (!bFindJson) {
    if (bFindJson = QFile::exists(tempJsonPath)) {
      jsonPath.swap(tempJsonPath);
    }
  }
  return bFindJson;
}


QSet<QString> GetRelatedJsonAbsPaths(const QStringList& paths) {
  QSet<QString> uniqueJsons;
  for (const QString& path : paths) {
    QString jsonPath;
    if (!getJsonPathFromFile(path, jsonPath)) { // no json related
      continue;
    }
    uniqueJsons.insert(jsonPath);
  }
  return uniqueJsons;
}

bool ChopImageTrailingNumberTimeStampTN(QString& imageBaseName) {
  // 增强: 输入为图片时, 允许去除
  // 1. 末尾 _tn.jpg
  // 2. 末尾 序号
  // 3. 末尾 时间戳
  int noTimestampLen = -1;
  QRegularExpressionMatch result;
  if (imageBaseName.endsWith(PathTool::THUMBNAIL_FILE_ABBR, Qt::CaseInsensitive)) {
    imageBaseName.chop(sizeof(PathTool::THUMBNAIL_FILE_ABBR) - 1);
  } else if ((result = ItemsPileCategory::IMG_PILE_NAME_PATTERN.match(imageBaseName)).hasMatch()) {
    imageBaseName = result.captured(1);
  } else if ((noTimestampLen = ItemsPileCategory::GetImageNoTimeStampPatternLength(imageBaseName)) >= 0) {
    imageBaseName = imageBaseName.left(noTimestampLen);
  } else {
    return false;
  }
  return true;
}
}
