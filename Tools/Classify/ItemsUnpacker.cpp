#include "ItemsUnpacker.h"
#include "PathTool.h"
#include "TypeFiltersNS.h"
#include "RelatedHelper.h"
#include "UndoRedo.h"
#include "Logger.h"

#include <QRegularExpression>
#include <QDir>

using namespace FileOperatorType;

QMap<QString, QStringList> ItemsUnpacker::GetFolder2ItemsMapByCurPath(const QString& path) {
  QDir rootPathDir(path, "", QDir::SortFlag::Name, QDir::Filter::Dirs | QDir::Filter::NoDotAndDotDot);
  QMap<QString, QStringList> folder2PileItems;
  for (const QString& subPath : rootPathDir.entryList()) {
    QDir pathDir{path + '/' + subPath, "", QDir::SortFlag::NoSort, QDir::Filter::Files};
    if (!pathDir.isEmpty(QDir::Filter::Dirs | QDir::Filter::NoDotAndDotDot)) {
      LOG_D("skip, folder existed in path[%s]", qPrintable(pathDir.absolutePath()));
      continue;
    }
    folder2PileItems[subPath] = pathDir.entryList();
  }
  return folder2PileItems;
}

bool ItemsUnpacker::CanExtractOut(const QStringList& items) {
  QString stdName;

  QString noNumberName;
  QRegularExpressionMatch result;
  for (const QString& medName : items) {
    QString baseName, dotExt;
    std::tie(baseName, dotExt) = PathTool::GetBaseNameExt(medName);
    noNumberName = baseName;
    const TypeFiltersNS::SceneComponentType typeEnum = TypeFiltersNS::GetTypeFromDotExtension(dotExt.toLower(), TypeFiltersNS::OTHER);
    switch (typeEnum) {
      case TypeFiltersNS::IMG: {
        RelatedHelper::ChopImageTrailingNumberTimeStampTN(noNumberName);
        break;
      }
      case TypeFiltersNS::VID: {
        noNumberName = baseName;
        break;
      }
      case TypeFiltersNS::JSON:
      case TypeFiltersNS::OTHER:
        break;
    }
    if (stdName.isEmpty()) {
      stdName = noNumberName;
      continue;
    }
    if (stdName != noNumberName) {
      return false;
    }
  }
  return true;
}

int ItemsUnpacker::operator()(const QString& path,                                 //
                                          const QMap<QString, QStringList>& folder2PileItems,  //
                                          const QStringList& alreadyExistItems) {
  int foldersNeedExtractCnt = 0, itemsExtractedOutCnt = 0;
  for (auto it = folder2PileItems.cbegin(); it != folder2PileItems.cend(); ++it) {
    const QString& folderName = it.key();
    const QStringList& files = it.value();
    if (files.size() < 2) {
      // this folder is not classfied by ItemsClassifier will not process here
      LOG_D("FolderName[%s] only contains %d item(s), skip", qPrintable(folderName), files.size());
      continue;
    }
    if (!CanExtractOut(files)) {
      LOG_D("path[%s] should not extract out", qPrintable(it.key()));
      continue;
    }
    int filesExtractedCnt = 0;
    for (const QString& file : files) {
      if (alreadyExistItems.contains(file)) {
        LOG_D("%s/%s already exist outside, move will failed, skip it", qPrintable(path), qPrintable(file));
        continue;
      }
      m_cmds.append(ACMD::GetInstMV(path + '/' + folderName, file, path));
      ++filesExtractedCnt;
    }
    itemsExtractedOutCnt += filesExtractedCnt;
    // recycle path + '/' + folderName
    m_cmds.append(ACMD::GetInstRMDIR(path, folderName));
    ++foldersNeedExtractCnt;
    LOG_D("Extract %d pile item(s) out of folder[%s]", files.size(), qPrintable(it.key()));
  }
  LOG_D("Extract %d item(s) total from %d folders", itemsExtractedOutCnt, foldersNeedExtractCnt);
  return foldersNeedExtractCnt;
}

int ItemsUnpacker::operator()(const QString& path) {
  QDir dirIt{path, "", QDir::SortFlag::Name, QDir::Filter::Files | QDir::Filter::Dirs | QDir::Filter::NoDotAndDotDot};
  const QStringList& alreadyExistItems = dirIt.entryList();
  const QMap<QString, QStringList>& folder2PileItems = GetFolder2ItemsMapByCurPath(path);
  return operator()(path, folder2PileItems, alreadyExistItems);
}

bool ItemsUnpacker::StartToRearrange() {
  const bool isAllSuccess = UndoRedo::GetInst().Do(m_cmds);
  LOG_D("%d rearrange cmd(s) execute result: bool[%d]", m_cmds.size(), isAllSuccess);
  return isAllSuccess;
}
