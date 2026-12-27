#ifndef JSON_DICT_H
#define JSON_DICT_H

#include <QVariantHash>
#include "JsonModelField.h"
#include "SortedUniqStrLst.h"

struct JsonPr {
  using UPDATER_FUNC = bool(JsonPr::*)(QString);
  static JsonPr fromJsonFile(const QString& jsonAbsFile);

  JsonPr() = default;
  explicit JsonPr(const QString& jsonAbsFile);
  explicit JsonPr(const QString& filePrePath, const QString& fileName, const QJsonObject& json);
  bool operator==(const JsonPr& rhs) const;
  bool operator<(const JsonPr& rhs) const;

  bool isLocalFile() { return !jsonFileName.isEmpty(); }
  bool Reload();
  bool WriteIntoFiles() const;
  QByteArray GetJsonBA() const;
  QString GetJsonPrepath() const {return m_Prepath;}
  QString GetJsonFileName() const {return jsonFileName;}
  inline QString GetItemsAbsPath(const QString& itemName) const {return GetJsonPrepath() + '/' + itemName;}
  inline QString GetJsonFileAbsPath() const { return GetItemsAbsPath(jsonFileName); }
  QStringList GetImagesAbsPath() const;
  QString GetVideoAbsPath() const;

// Json Key and Value
#define JSON_KEY_ITEM(enu, enumVal, defValue, enhanceDefVal, generalDataType, format, writer, initer, jsonWriter) decltype(enhanceDefVal) m_##enu = enhanceDefVal;
  JSON_MODEL_FIELD_MAPPING
#undef JSON_KEY_ITEM

  QString jsonFileName;
  mutable QString hintNameWithCast;
  mutable QString hintCast;
  mutable QString hintStudio;
  mutable bool bModified{false};

  enum OP_RET {
    E_JSON_NOT_EXIST = -1000,      //
    E_JSON_NEW_NAME_OCCUPID,       //
    E_JSON_FILE_RENAME_FAILED,     //
    E_RELATED_FILE_RENAME_FAILED,  //
    E_OK = 0,                      //
  };
  bool SyncNameValueFromFileBaseName();
  QString FindVideoAbsPath() const;
  bool UpdateVideoSizeField(QString videoAbsPath="");
  bool UpdateDurationField(QString videoAbsPath="");

  bool UpdateVideoMD5FieldCore(QString videoAbsPath="", bool bEntireFile=false);
  bool UpdateVideoMD5Field(QString videoAbsPath="");
  bool UpdateVideoFullMD5Field(QString videoAbsPath="");

  bool ConstructCastStudioValue();  // contruct cast/studio
  bool ClearCastStudioValue();      // clear cast/studio
  bool SetStudio(const QString& studio);
  bool SetCastOrTags(const QString& val, JsonModelField::FIELD_OP_TYPE fieldType, JsonModelField::FIELD_OP_MODE fieldMode);
  bool BuildNameHintWithCast() const;
  void HintForCastStudio(const QString& selectedText, bool& studioChanged, bool& castChanged) const;

  void RejectBaseNameHint();
  void RejectCastHint();
  void RejectStudioHint();

  bool checkMd5AndVidNameConsistency() const;
};

#endif
