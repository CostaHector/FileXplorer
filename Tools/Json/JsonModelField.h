#ifndef JSONMODELFIELD_H
#define JSONMODELFIELD_H

#include "PublicStringMacro.h"
#include <QString>
#include <QVariant>

/* Performers deprecated, Use Cast instead */
#define JSON_MODEL_FIELD_MAPPING                                                                                                                                        \
JSON_KEY_ITEM(Prepath, 0, QString{}, QString{}, /*           */ GeneralDataType::Type::PLAIN_STR, /*      */ DataFormatter::formatDefault, DataFormatter::writeQString, DataFormatter::initQString, DataFormatter::writeJsonObjectQString) \
    JSON_FILE_KEY_MAPPING

#define JSON_FILE_KEY_MAPPING                                                                                                                                                                       \
    JSON_KEY_ITEM(Name, 1, QString{}, QString{}, /*              */ GeneralDataType::Type::PLAIN_STR, /*      */ DataFormatter::formatDefault, DataFormatter::writeQString, DataFormatter::initQString, DataFormatter::writeJsonObjectQString) \
    JSON_KEY_ITEM(Cast, 2, QStringList{}, SortedUniqStrLst{}, /* */ GeneralDataType::Type::COMMA_SEPERATED_STR_LIST_CAST_CHECKER, /* */ DataFormatter::formatSortedLst, DataFormatter::writeSortedLst, DataFormatter::initCastSortedLst, DataFormatter::writeJsonObjectSortedStrLst) \
    JSON_KEY_ITEM(Studio, 3, QString{}, QString{}, /*            */ GeneralDataType::Type::LINE_EDIT_VENDOR_CHECKER, /*              */ DataFormatter::formatDefault, DataFormatter::writeQString, DataFormatter::initStudioQString, DataFormatter::writeJsonObjectQString) \
    JSON_KEY_ITEM(Tags, 4, QStringList{}, SortedUniqStrLst{}, /* */ GeneralDataType::Type::PLAIN_STR, /*      */ DataFormatter::formatSortedLst, DataFormatter::writeSortedLst, DataFormatter::initSortedLst, DataFormatter::writeJsonObjectSortedStrLst) \
    JSON_KEY_ITEM(Uploaded, 5, QString{}, QString{}, /*          */ GeneralDataType::Type::PLAIN_STR, /*      */ DataFormatter::formatDefault, DataFormatter::writeQString, DataFormatter::initQString, DataFormatter::writeJsonObjectQString) \
    JSON_KEY_ITEM(Rate, 6, (int)0, (int)0, /*                    */ GeneralDataType::Type::PLAIN_INT, /*      */ DataFormatter::formatDefault, DataFormatter::writeInt, DataFormatter::initInt, DataFormatter::writeJsonObjectInt) \
    JSON_KEY_ITEM(Size, 7, (qint64)0, (qint64)0, /*              */ GeneralDataType::Type::PLAIN_LONGLONG, /* */ DataFormatter::formatFileSizeGMKB, DataFormatter::writeqint64, DataFormatter::initFileSizeQint64, DataFormatter::writeJsonObjectFileSizeQint64) \
    JSON_KEY_ITEM(Resolution, 8, QString{}, QString{}, /*        */ GeneralDataType::Type::PLAIN_STR, /*      */ DataFormatter::formatDefault, DataFormatter::writeQString, DataFormatter::initQString, DataFormatter::writeJsonObjectQString)     \
    JSON_KEY_ITEM(Bitrate, 9, QString{}, QString{}, /*           */ GeneralDataType::Type::PLAIN_STR, /*      */ DataFormatter::formatDefault, DataFormatter::writeQString, DataFormatter::initQString, DataFormatter::writeJsonObjectQString)      \
    JSON_KEY_ITEM(Hot, 10, QStringList{}, SortedUniqStrLst{}, /* */ GeneralDataType::Type::PLAIN_STR, /*      */ DataFormatter::formatSortedLst, DataFormatter::writeSortedLst, DataFormatter::initSortedLst, DataFormatter::writeJsonObjectSortedStrLst)  \
    JSON_KEY_ITEM(Duration, 11, (int)0, (int)0, /*               */ GeneralDataType::Type::PLAIN_INT, /*      */ DataFormatter::formatDurationISO, DataFormatter::writeInt, DataFormatter::initInt, DataFormatter::writeJsonObjectInt) \
    JSON_KEY_ITEM(ImgName, 12, QStringList{}, QStringList{}, /*  */ GeneralDataType::Type::PLAIN_STR, /*      */ DataFormatter::formatQStringLst, DataFormatter::writeQStringLst, DataFormatter::initQStringLst, DataFormatter::writeJsonObjectQStringLst)   \
    JSON_KEY_ITEM(VidName, 13, QString{}, QString{}, /*          */ GeneralDataType::Type::PLAIN_STR, /*      */ DataFormatter::formatDefault, DataFormatter::writeQString, DataFormatter::initQString, DataFormatter::writeJsonObjectQString) \
    JSON_KEY_ITEM(ContentFixed, 14, false, false, /*             */ GeneralDataType::Type::PLAIN_BOOL,/*      */ DataFormatter::formatBool, DataFormatter::writeBool, DataFormatter::initBool, DataFormatter::writeJsonObjectBool) \
    JSON_KEY_ITEM(MD5, 15, QString{}, QString{}, /*              */ GeneralDataType::Type::PLAIN_STR, /*      */ DataFormatter::formatDefault, DataFormatter::writeQString, DataFormatter::initQString, DataFormatter::writeJsonObjectQString) \
    JSON_KEY_ITEM(FullMD5, 16, QString{}, QString{}, /*          */ GeneralDataType::Type::PLAIN_STR, /*      */ DataFormatter::formatDefault, DataFormatter::writeQString, DataFormatter::initQString, DataFormatter::writeJsonObjectQString) \
    JSON_KEY_ITEM(Detail, 17, QString{}, QString{}, /*           */ GeneralDataType::Type::MULTI_LINE_STR, /* */ DataFormatter::formatDefault, DataFormatter::writeQString, DataFormatter::initQString, DataFormatter::writeJsonObjectQString) \

namespace JsonModelField {

// Key, enum like Name=0, Cast=1, ...,
enum FIELD_E {
  JSON_KEY_BEGIN,
#define JSON_KEY_ITEM(enu, val, def, enhanceDef, generalDataType, format, writer, initer, jsonWriter) enu = val,
  JSON_MODEL_FIELD_MAPPING
#undef JSON_KEY_ITEM
      JSON_KEY_BUTT,
};

// Default Value: variable like JSON_DEF_VAL_Name="", JSON_DEF_VAL_Cast=QStringList{}
#define JSON_KEY_ITEM(enu, val, def, enhanceDef, generalDataType, format, writer, initer, jsonWriter) static const auto JSON_DEF_VAL_##enu = def;
JSON_FILE_KEY_MAPPING
#undef JSON_KEY_ITEM

// DV_TABLE_HEADERS_COUNT

constexpr const char* JSON_TABLE_HEADERS[]{
#define JSON_KEY_ITEM(enu, val, def, enhanceDef, generalDataType, format, writer, initer, jsonWriter) ENUM_2_STR(enu),
  JSON_MODEL_FIELD_MAPPING
#undef JSON_KEY_ITEM
};
constexpr int JSON_TABLE_HEADERS_COUNT = sizeof(JSON_TABLE_HEADERS) / sizeof(JSON_TABLE_HEADERS[0]);

QVariantHash GetJsonDictDefault(const QString& jsonBaseName = "");

QVariantHash ConstructJsonDict (
#define JSON_KEY_ITEM(enu, val, def, enhanceDef, generalDataType, format, writer, initer, jsonWriter) decltype(def) _##enu = def,
    JSON_FILE_KEY_MAPPING
#undef JSON_KEY_ITEM
    void* P_DONT_USE_ME = nullptr
    );

QByteArray ConstructJsonByteArray (
#define JSON_KEY_ITEM(enu, val, def, enhanceDef, generalDataType, format, writer, initer, jsonWriter) decltype(def) _##enu = def,
    JSON_FILE_KEY_MAPPING
#undef JSON_KEY_ITEM
    void* P_DONT_USE_ME = nullptr
    );

enum class FIELD_OP_TYPE { CAST = 0, TAGS = 1, BUTT };
static const QString FIELD_OP_TYPE_ARR[(int)FIELD_OP_TYPE::BUTT]{
    ENUM_2_STR(CAST),
    ENUM_2_STR(TAGS),
};
enum class FIELD_OP_MODE { SET = 0, APPEND = 1, REMOVE = 2, CLEAR = 3, BUTT };
static const QString FIELD_OP_MODE_ARR[(int)FIELD_OP_MODE::BUTT]{
    ENUM_2_STR(SET),
    ENUM_2_STR(APPEND),
    ENUM_2_STR(REMOVE),
};
}  // namespace JsonKey

#endif  // JSONMODELFIELD_H
