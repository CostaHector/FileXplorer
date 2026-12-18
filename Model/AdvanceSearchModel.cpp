#include "AdvanceSearchModel.h"
#include "NotificatorMacro.h"
#include "PathTool.h"
#include "ImageTool.h"
#include "DataFormatter.h"
#include "InputDialogHelper.h"

void AdvanceSearchModel::updateSearchResultList() {
  using namespace FilePropertyHelper;
  FilePropertyInfoList allItemsUnderThisPath;
  QDirIterator it{m_rootPath, m_filters, m_iteratorFlags};
  QString rel2searchItem;
  QString fileName;
  const int ROOT_PATH_N_WITH_NO_TRAILING_SLASH = m_rootPath.size();
  using namespace PathTool;
  while (it.hasNext()) {
    it.next();
    QFileInfo fi{it.fileInfo()};
    fileName = fi.fileName();
    rel2searchItem = GetRelPathFromRootRelName(ROOT_PATH_N_WITH_NO_TRAILING_SLASH, fi.filePath(), fileName.size());
    allItemsUnderThisPath.append(FilePropertyInfo{fileName, fi.size(), GetDotFileExtension(fileName), fi.lastModified(), rel2searchItem});
  }
  // C:/A/B/C
  // C:/A   file
  std::sort(allItemsUnderThisPath.begin(), allItemsUnderThisPath.end());
  LOG_D("%d item(s) find out under path [%s] with QDir::Filters[%d]", allItemsUnderThisPath.size(), qPrintable(m_rootPath), int(m_filters));
  beginResetModel();
  allItemsUnderThisPath.swap(m_itemsLst);
  endResetModel();
}

void AdvanceSearchModel::forceRefresh() {
  if (!checkPathNeed(m_rootPath, true)) {
    return;
  }
  updateSearchResultList();
}

QStringList AdvanceSearchModel::RelativePath2RelatedFiles(const QModelIndexList& indexes) const {
  QStringList relativesPaths2Root;
  relativesPaths2Root.reserve(indexes.size());
  for (const QModelIndex& index : indexes) {
    if (!index.isValid()) {
      continue;
    }
    relativesPaths2Root.push_back(m_itemsLst[index.row()].GetRelativePathToRoot());
  }
  return relativesPaths2Root;
}

bool AdvanceSearchModel::checkPathNeed(const QString& path, const bool queryWhenSearchUnderLargeDirectory) {
  // when you need to call updateSearchResultList after checkPathNeed.
  // queryWhenSearchUnderLargeDirectory is most likely set to be true
  const QString& stdPath = PathTool::GetWinStdPath(path);
  if (stdPath.isEmpty()) {
    LOG_WARN_NP("[Abort]Search under empty path", stdPath);
    return false;
  }
  if (!QFileInfo(stdPath).isDir()) {
    LOG_WARN_NP("[Abort]Search under inexist path", stdPath);
    return false;
  }
  const bool bSkipProceed{queryWhenSearchUnderLargeDirectory         //
                          && PathTool::isPathAtShallowDepth(stdPath) //
                          && !InputDialogHelper::YesOrCancelBox(QMessageBox::Icon::Question, QIcon{}, "Confirm search(May cause lag)?", //
                                                                QString{"A Large Directory:  under [%1]"}.arg(stdPath), "", "")};
  if (bSkipProceed) { // C:/A
    LOG_INFO_NP("User cancel search under large directory(may lag)", stdPath);
    return false;
  }
  return true;
}

void AdvanceSearchModel::setRootPath(const QString& path) {
  ClearCopyAndCutDict();
  if (!checkPathNeed(path, true)) { // first time
    return;
  }
  if (m_rootPath == path) {
    return;
  }
  m_rootPath = path;
  LOG_D("set rootPath:%s", qPrintable(m_rootPath));
  updateSearchResultList();
}

void AdvanceSearchModel::setFilter(QDir::Filters newFilters) {
  initFilter(newFilters);
  if (!checkPathNeed(m_rootPath, true)) {
    return;
  }
  updateSearchResultList();
  LOG_D("setFilter: %d", (int) m_filters);
}

QVariant AdvanceSearchModel::data(const QModelIndex& index, int role) const {
  if (!index.isValid()) {
    return {};
  }
  const int r = index.row();
  if (r < 0 || r >= rowCount()) {
    return {};
  }
  using namespace FilePropertyHelper;
  const auto& item = m_itemsLst[r];
  if (role == Qt::DisplayRole) {
    switch (index.column()) {
#define SEARCH_OUT_FILE_INFO_KEY_ITEM(enu, enumVal, VariableType, formatter) \
  case FilePropertyHelper::enu: \
    return formatter(item.m_##enu);         //
      SEARCH_OUT_FILE_INFO_KEY_MAPPING_MAIN //
#undef SEARCH_OUT_FILE_INFO_KEY_ITEM        //
          default : return {};
    }
  } else if (role == Qt::DecorationRole && index.column() == PropColumnE::Name) {
    if (mCutIndexes.contains(rootPath(), r)) {
      static const QIcon CUT_ICON{":img/CUT_ITEM"};
      return CUT_ICON;
    } else if (mCopyIndexes.contains(rootPath(), r)) {
      static const QIcon COPY_ICON{":img/COPY_ITEM"};
      return COPY_ICON;
    } else if (item.m_Type.isEmpty()) {
      static const QIcon dirIcon = ImageTool::GetBuiltInIcon(QStyle::StandardPixmap::SP_DirIcon); // or ":img/FOLDER"
      return dirIcon;
    } else {
      return ImageTool::GetIconFromCached('*' + item.m_Type);
    }
  } else if (role == Qt::TextAlignmentRole) {
    if (index.column() == PropColumnE::Size) {
      return Qt::AlignRight;
    }
    return int(Qt::AlignLeft | Qt::AlignVCenter); // AlignTop:换行
  } else if (role == Qt::ForegroundRole) {
    if (m_disableList.contains(index)) {
      static const QColor DISABLE_COLOR{Qt::GlobalColor::lightGray};
      return DISABLE_COLOR;
    } else if (!QFile::exists(filePath(index))) {
      static const QColor RECYCLE_COLOR{Qt::GlobalColor::red};
      return RECYCLE_COLOR;
    }
  }
  return {};
}
// headerData Template use me
QVariant AdvanceSearchModel::headerData(int section, Qt::Orientation orientation, int role) const {
  if (orientation == Qt::Vertical) {
    if (role == Qt::DisplayRole) {
      return section + 1;
    } else if (role == Qt::TextAlignmentRole) {
      return Qt::AlignRight;
    }
  } else if (0 <= section && section < columnCount() && role == Qt::DisplayRole) {
    return FilePropertyHelper::SEARCH_TABLE_HEADERS[section];
  }
  return QAbstractTableModel::headerData(section, orientation, role);
}

void AdvanceSearchModel::appendDisable(const QModelIndex& ind) {
  if (!ind.isValid()) {
    return;
  }
  if (m_disableList.contains(ind)) {
    return;
  }
  m_disableList.insert(ind);
  emit dataChanged(ind, ind, {Qt::ForegroundRole});
}

void AdvanceSearchModel::removeDisable(const QModelIndex& ind) {
  if (!m_disableList.contains(ind)) {
    return;
  }
  m_disableList.remove(ind);
  if (!ind.isValid()) {
    return;
  }
  emit dataChanged(ind, ind, {Qt::ForegroundRole});
}

void AdvanceSearchModel::clearDisables() {
  decltype(m_disableList) tmp;
  tmp.swap(m_disableList);
  foreach (const QModelIndex& ind, tmp) {
    emit dataChanged(ind, ind, {Qt::ForegroundRole});
  }
}
int AdvanceSearchModel::RecycleSomething(const QModelIndexList& recycleIndexes) {
  const int backCol = columnCount() - 1;
  if (backCol < 0) {
    return 0;
  }
  QList<int> uniqueAscRows = ModelTools::GetSortedUniqueRowsFromIndexes(recycleIndexes);
  for (const auto& pr: ModelTools::MergeList2SectionsRange(uniqueAscRows)) {
    emit dataChanged(index(pr.first, backCol), index(pr.second, backCol), {Qt::ForegroundRole});
  }
  return uniqueAscRows.size();
}
