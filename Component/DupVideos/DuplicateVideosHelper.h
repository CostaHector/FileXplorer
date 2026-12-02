#ifndef DUPLICATEVIDEOSHELPER_H
#define DUPLICATEVIDEOSHELPER_H

#include <QString>
#include "PublicStringMacro.h"

#define DUP_VIDEO_META_INFO_KEY_MAPPING \
  DUP_VIDEO_META_INFO_KEY_ITEM(Name, 0, QString, DataFormatter::formatDefault) \
  DUP_VIDEO_META_INFO_KEY_ITEM(Size, 1, qint64, DataFormatter::formatFileSizeGMKB) \
  DUP_VIDEO_META_INFO_KEY_ITEM(Duration, 2, int, DataFormatter::formatDurationISOMs) \
  DUP_VIDEO_META_INFO_KEY_ITEM(ModifiedDate, 3, qint64, DataFormatter::formatDateIso) \
  DUP_VIDEO_META_INFO_KEY_ITEM(AbsPath, 4, QString, DataFormatter::formatDefault) \
  DUP_VIDEO_META_INFO_KEY_ITEM(Hash, 5, QString, DataFormatter::formatDefault) \
  DUP_VIDEO_META_INFO_KEY_ITEM(GroupId, 6, int, DataFormatter::formatDefault) \

namespace DuplicateVideoMetaInfo {
constexpr int DEFAULT_GROUP_ID_IN_TABLE{0};
enum DVColumnE {
#define DUP_VIDEO_META_INFO_KEY_ITEM(enu, enumVal, VariableType, formatter) enu = enumVal,
  DUP_VIDEO_META_INFO_KEY_MAPPING
#undef DUP_VIDEO_META_INFO_KEY_ITEM
};

constexpr const char* DV_TABLE_HEADERS[] {
#define DUP_VIDEO_META_INFO_KEY_ITEM(enu, enumVal, VariableType, formatter) #enu,
  DUP_VIDEO_META_INFO_KEY_MAPPING
    #undef DUP_VIDEO_META_INFO_KEY_ITEM
};
constexpr int DV_TABLE_HEADERS_COUNT = sizeof(DV_TABLE_HEADERS) / sizeof(DV_TABLE_HEADERS[0]);

struct DVInfo {
#define DUP_VIDEO_META_INFO_KEY_ITEM(enu, enumVal, VariableType, formatter) VariableType m_##enu;
  DUP_VIDEO_META_INFO_KEY_MAPPING
#undef DUP_VIDEO_META_INFO_KEY_ITEM

  bool operator==(const DVInfo& rhs) const {
    return true
#define DUP_VIDEO_META_INFO_KEY_ITEM(enu, enumVal, VariableType, formatter) && m_##enu == rhs.m_##enu
        DUP_VIDEO_META_INFO_KEY_MAPPING
#undef DUP_VIDEO_META_INFO_KEY_ITEM
        ;
  }
};

}
using DupVidMetaInfoList = QList<DuplicateVideoMetaInfo::DVInfo>;

// C:/DISK/F24 => C__DISK_F24
// /home/costa/Document => _HOME_COSTA_DOCUMENT
QString GetTableName(const QString& pathName);
// DISK_F24 => C:/DISK/F24
// _HOME_COSTA_DOCUMENT => /home/costa/Document
QString TableName2Path(const QString& tableName);

struct DupVidTableName2RecordCount {
  QString tableName;
  int count;
  bool operator==(const DupVidTableName2RecordCount& rhs) const { return tableName == rhs.tableName && count == rhs.count; }
  bool operator<(const DupVidTableName2RecordCount& rhs) const { return tableName < rhs.tableName || (tableName == rhs.tableName && count < rhs.count); }
};
using DupVidTableName2RecordCountList = QList<DupVidTableName2RecordCount>;

#define REDUNDANT_VIDEO_ENUM_VALUE_MAPPING \
  DECIDE_BY_ITEM(SIZE, 0)                  \
  DECIDE_BY_ITEM(DURATION, 1)              \
  DECIDE_BY_ITEM(SIZE_AND_DURATION, 2)     \
  DECIDE_BY_ITEM(GROUP_ID, 3)               \

namespace DuplicateVideoDetectionCriteria {
enum class DVCriteriaE {
  // add after BEGIN
  BEGIN_DEFAULT = 0,
#define DECIDE_BY_ITEM(enu, val) enu = val,
  REDUNDANT_VIDEO_ENUM_VALUE_MAPPING
#undef DECIDE_BY_ITEM
  // add before BUTT
  END_BUTT,
};
static constexpr DVCriteriaE DEFAULT_VD_CRITERIA_E = DVCriteriaE::BEGIN_DEFAULT;

inline DVCriteriaE GroupByModeInt2Enum(int groupByModeInt) {
  if (groupByModeInt < (int)DVCriteriaE::BEGIN_DEFAULT || groupByModeInt >= (int)DVCriteriaE::END_BUTT) {
    return DEFAULT_VD_CRITERIA_E;
  }
  return static_cast<DVCriteriaE>(groupByModeInt);
}

inline const char* c_str(DVCriteriaE dvCriteria) {
  if (dvCriteria < DVCriteriaE::BEGIN_DEFAULT || dvCriteria >= DVCriteriaE::END_BUTT) {
    return "unknown dv criteria";
  }
  static constexpr const char* DV_CRITERIA_E_2_CHAR_ARRAY[(int)DVCriteriaE::END_BUTT] {
#define DECIDE_BY_ITEM(enu, val) ENUM_2_STR(enu),
    REDUNDANT_VIDEO_ENUM_VALUE_MAPPING
    #undef DECIDE_BY_ITEM
  };
  return DV_CRITERIA_E_2_CHAR_ARRAY[(int)dvCriteria];
}
}  // namespace DuplicateVideoDetectionCriteria

constexpr int INVALID_LEFT_SELECTED_ROW = -1;

using GroupedDupVidList = QList<DupVidMetaInfoList>;
using GroupedDupVidListArr = GroupedDupVidList[(int)DuplicateVideoDetectionCriteria::DVCriteriaE::END_BUTT];

#endif  // DUPLICATEVIDEOSHELPER_H
