#include "CastBaseDb.h"
#include "JsonHelper.h"
#include "NameTool.h"
#include "CastPsonFileHelper.h"
#include "ItemsPileCategory.h"
#include "TypeFiltersNS.h"
#include "PublicStringMacro.h"
#include "PublicVariable.h"
#include "StringTool.h"
#include "Logger.h"

#include <QSqlRecord>
#include <QSqlQuery>
#include <QSqlField>
#include <QSqlError>
#include <QDirIterator>

using namespace CastDbModelField;

const QString CastBaseDb::CREATE_PERF_TABLE_TEMPLATE  //
    {"CREATE TABLE IF NOT EXISTS `%1` ("                //
#define PSON_KEY_ITEM(enu, enumVal, defaultValue, sqlRecordToValueFunc, tblFieldDefinition) + tblFieldDefinition.arg(ENUM_2_STR(enu)).arg(defaultValue)
      PSON_MODEL_FIELD_MAPPING
#undef PSON_KEY_ITEM
     + QString(R"( PRIMARY KEY (%1));)").arg(ENUM_2_STR(Name))
    };

const QString INSERT_FULL_FIELDS_TEMPLATE  //
    {"REPLACE INTO `%1` "                  //
     + QString(R"(
(`%1`, `%2`, `%3`, `%4`, `%5`, `%6`, `%7`, `%8`, `%9`, `%10`, `%11`, `%12`)
VALUES(:1, :2, :3, :4, :5, :6, :7, :8, :9, :10, :11, :12);)")
           .arg(ENUM_2_STR(Name))
           .arg(ENUM_2_STR(Rate))
           .arg(ENUM_2_STR(ALIAS))
           .arg(ENUM_2_STR(Tags))
           .arg(ENUM_2_STR(Ori))
           .arg(ENUM_2_STR(Height))
           .arg(ENUM_2_STR(Size))
           .arg(ENUM_2_STR(Nation))
           .arg(ENUM_2_STR(Birth))
           .arg(ENUM_2_STR(Vids))
           .arg(ENUM_2_STR(Imgs))
           .arg(ENUM_2_STR(Detail))
    };

enum INSERT_FULL_FIELDS_TEMPLATE_FIELD {
  INSERT_FULL_FIELDS_TEMPLATE_FIELD_Name = 0,
  INSERT_FULL_FIELDS_TEMPLATE_FIELD_Rate,
  INSERT_FULL_FIELDS_TEMPLATE_FIELD_ALIAS,
  INSERT_FULL_FIELDS_TEMPLATE_FIELD_Tags,
  INSERT_FULL_FIELDS_TEMPLATE_FIELD_Ori,
  INSERT_FULL_FIELDS_TEMPLATE_FIELD_Height,
  INSERT_FULL_FIELDS_TEMPLATE_FIELD_Size,
  INSERT_FULL_FIELDS_TEMPLATE_FIELD_Nation,
  INSERT_FULL_FIELDS_TEMPLATE_FIELD_Birth,
  INSERT_FULL_FIELDS_TEMPLATE_FIELD_Vids,
  INSERT_FULL_FIELDS_TEMPLATE_FIELD_Imgs,
  INSERT_FULL_FIELDS_TEMPLATE_FIELD_Detail,
};

/* When Name is the only primary key and no other fields.
 * INSERT INTO `TABLE` (`%1`, `%2`, `%3`) VALUES (:%1, :%2, :%3) ON CONFLICT(%1) DO UPDATE SET `%2`=:%2, `%3`=:%3;
 * is same as follows. Otherwise field not specified will be null or default(replace into: delete and insert) */
const QString INSERT_NAME_ORI_IMGS_TEMPLATE  //
    {"INSERT INTO `%1`" +
     QString{R"((`%1`, `%2`, `%3`) VALUES (?1, ?2, ?3) ON CONFLICT(`%1`) DO UPDATE SET `%2`=?4, `%3`=?5;)"}.arg(ENUM_2_STR(Name),
                                                                                                                ENUM_2_STR(Ori),
                                                                                                                ENUM_2_STR(Imgs))};

enum INSERT_NAME_ORI_IMGS_TEMPLATE_FIELD {  //  DO UPDATE SET `%2`=:%3, `%3`=:%4; must!
  INSERT_NAME_ORI_IMGS_TEMPLATE_FIELD_Name = 0,
  INSERT_NAME_ORI_IMGS_TEMPLATE_FIELD_Ori,
  INSERT_NAME_ORI_IMGS_TEMPLATE_FIELD_Imgs,
  INSERT_NAME_ORI_IMGS_TEMPLATE_FIELD_Ori_VALUE,
  INSERT_NAME_ORI_IMGS_TEMPLATE_FIELD_Imgs_VALUE,
};

// 数值参数占位符即便要填入的值一样也不可重用, 例如:1, :2, :2, 有两个:2会出错, 需要改占位符:1, :2, :3
const QString INSERT_PERF_AND_ALIAS_TEMPLATE  //
    {"INSERT INTO `%1` "                    //
     + QString{R"(
(`%1`,`%2`,`%3`) VALUES (:1, :2, :3)
ON CONFLICT(`%1`) DO UPDATE SET
`%2` = excluded.`%2`,
`%3` = excluded.`%3`;
)"}.arg(ENUM_2_STR(Name), ENUM_2_STR(ALIAS), ENUM_2_STR(Ori))};

enum INSERT_PERF_AND_ALIAS_TEMPLATE_FIELD {
  INSERT_PERF_AND_ALIAS_TEMPLATE_FIELD_Name = 0,
  INSERT_PERF_AND_ALIAS_TEMPLATE_FIELD_ALIAS,
  INSERT_PERF_AND_ALIAS_TEMPLATE_FIELD_ORI,
};

int CastBaseDb::ReadFromImageHost(const QString& imgsHostOriPath) {
  if (!QFileInfo(imgsHostOriPath).isDir()) {
    LOG_W("Directory[%s] not exist", qPrintable(imgsHostOriPath));
    return FD_NOT_DIR;
  }

  auto db = GetDb();
  if (!CheckValidAndOpen(db)) {
    return FD_DB_OPEN_FAILED;
  }
  SafeTransaction safeTrans{db};
  if (!safeTrans) {
    return FD_TRANSACTION_FAILED;
  }

  QSqlQuery qry{db};
  if (!qry.prepare(INSERT_NAME_ORI_IMGS_TEMPLATE.arg(DB_TABLE::PERFORMERS))) {
    LOG_W("prepare command[%s] failed: %s",  //
          qPrintable(qry.executedQuery()), qPrintable(qry.lastError().text()));
    return FD_PREPARE_FAILED;
  }

  const TCast2OriImgs& cast2OriImgs = FromFileSystemStructure(imgsHostOriPath);
  int succeedCnt = 0;
  for (auto mpIt = cast2OriImgs.cbegin(); mpIt != cast2OriImgs.cend(); ++mpIt) {
    const QString& perf = mpIt.key();
    const QString& ori = mpIt.value().first;
    const QString& imgsStr = mpIt.value().second.join(StringTool::PERFS_VIDS_IMGS_SPLIT_CHAR);  // img seperated by \n
    qry.bindValue(INSERT_NAME_ORI_IMGS_TEMPLATE_FIELD_Name, perf);
    qry.bindValue(INSERT_NAME_ORI_IMGS_TEMPLATE_FIELD_Ori, ori);
    qry.bindValue(INSERT_NAME_ORI_IMGS_TEMPLATE_FIELD_Imgs, imgsStr);
    qry.bindValue(INSERT_NAME_ORI_IMGS_TEMPLATE_FIELD_Ori_VALUE, ori);
    qry.bindValue(INSERT_NAME_ORI_IMGS_TEMPLATE_FIELD_Imgs_VALUE, imgsStr);
    if (!qry.exec()) {
      LOG_W("replace[%s] failed: %s",  //
            qPrintable(qry.executedQuery()), qPrintable(qry.lastError().text()));
      return FD_EXEC_FAILED;
    }
    ++succeedCnt;
  }

  if (!safeTrans.commit()) {
    return FD_COMMIT_FAILED;
  }
  qry.finish();
  LOG_D("Read %d perfs out from path[%s] succeed", succeedCnt, qPrintable(imgsHostOriPath));
  return succeedCnt;
}

int CastBaseDb::LoadFromPsonFile(const QString& imgsHostOriPath) {
  if (!QFileInfo(imgsHostOriPath).isDir()) {
    LOG_W("Directory[%s] not exist", qPrintable(imgsHostOriPath));
    return FD_NOT_DIR;
  }

  auto db = GetDb();
  if (!CheckValidAndOpen(db)) {
    return FD_DB_OPEN_FAILED;
  }
  SafeTransaction safeTrans{db};
  if (!safeTrans) {
    return FD_TRANSACTION_FAILED;
  }

  QSqlQuery qry{db};
  if (!qry.prepare(INSERT_FULL_FIELDS_TEMPLATE.arg(DB_TABLE::PERFORMERS))) {
    LOG_W("prepare command[%s] failed: %s",  //
          qPrintable(qry.executedQuery()), qPrintable(qry.lastError().text()));
    return FD_PREPARE_FAILED;
  }

  int succeedCnt = 0;
  QDirIterator it{imgsHostOriPath, {"*.pson"}, QDir::Filter::Files, QDirIterator::IteratorFlag::Subdirectories};
  using namespace CastDbModelField;
  while (it.hasNext()) {
    const QString psonPath = it.next();
    const QVariantHash& pson = JsonHelper::MovieJsonLoader(psonPath);
    if (pson.isEmpty()) {
      LOG_D("psonPath[%s] is empty", qPrintable(psonPath));
      continue;
    }

#define PSON_KEY_ITEM(enu, enumVal, defaultValue, sqlRecordToValueFunc, tblFieldDefinition) qry.bindValue(INSERT_FULL_FIELDS_TEMPLATE_FIELD_##enu, pson[ENUM_2_STR(enu)]);
    PSON_MODEL_FIELD_MAPPING
#undef PSON_KEY_ITEM

    if (!qry.exec()) {
      LOG_W("replace[%s] failed: %s",  //
            qPrintable(qry.executedQuery()), qPrintable(qry.lastError().text()));
      return FD_EXEC_FAILED;
    }
    ++succeedCnt;
  }

  if (!safeTrans.commit()) {
    return FD_COMMIT_FAILED;
  }
  qry.finish();
  LOG_D("Read %d perfs out from path[%s] succeed", succeedCnt, qPrintable(imgsHostOriPath));
  return succeedCnt;
}

QList<CastBaseDb::stCastNeedInsert> CastBaseDb::ParseFreqName2AkaNameList(const QString& perfsText) {
  QList<CastBaseDb::stCastNeedInsert> castsList;

  NameTool nt;

  const QStringList perfsList = perfsText.split(StringTool::PERFS_VIDS_IMGS_SPLIT_CHAR, Qt::SkipEmptyParts);
  for (QString namesPartText : perfsList) {
    if (namesPartText.isEmpty()) {
      continue;
    }

    QString castOri = CastDbModelField::DEFAULT_ORI;
    const int lastSemiColonIndex = namesPartText.lastIndexOf(';');
    if (lastSemiColonIndex != -1) {
      castOri = namesPartText.mid(lastSemiColonIndex + 1).trimmed();
      namesPartText = namesPartText.left(lastSemiColonIndex).trimmed();
    }

    QStringList allNamesList = nt(namesPartText);
    if (allNamesList.isEmpty()) {
      continue;
    }
    // Example 1(freqName):
    // Example 2(freqName, alias):
    // Example 3(freqName, alias; ori):
    const QString mostFreqUsedName = allNamesList.front();
    allNamesList.pop_front();

    const QString aliasText = allNamesList.join(",");

    castsList.push_back(CastBaseDb::stCastNeedInsert{mostFreqUsedName, aliasText, castOri});
  }
  return castsList;
}

int CastBaseDb::AppendCastFromMultiLineInput(const QString& perfsText) {
  QList<CastBaseDb::stCastNeedInsert> perfs = ParseFreqName2AkaNameList(perfsText);
  if (perfs.isEmpty()) {
    LOG_D("Read no perfs out from text");
    return FD_SKIP;
  }
  LOG_D("Read %d perf(s) out from text", perfs.size());

  auto db = GetDb();
  if (!CheckValidAndOpen(db)) {
    return FD_DB_OPEN_FAILED;
  }
  if (!db.transaction()) {
    LOG_W("start the %dth transaction failed: %s", 1, qPrintable(db.lastError().text()));
    return FD_TRANSACTION_FAILED;
  }

  QSqlQuery qry{db};
  if (!qry.prepare(INSERT_PERF_AND_ALIAS_TEMPLATE.arg(DB_TABLE::PERFORMERS))) {
    LOG_W("prepare command[%s] failed: %s", qPrintable(qry.executedQuery()), qPrintable(qry.lastError().text()));
    return FD_PREPARE_FAILED;
  }
  int succeedCnt = 0;
  // update aka by new value if name conflict
  for (const CastBaseDb::stCastNeedInsert& cast: perfs) {
    qry.bindValue(INSERT_PERF_AND_ALIAS_TEMPLATE_FIELD_Name, cast.freqUsedName);
    qry.bindValue(INSERT_PERF_AND_ALIAS_TEMPLATE_FIELD_ALIAS, cast.aliasNamesCSV);
    qry.bindValue(INSERT_PERF_AND_ALIAS_TEMPLATE_FIELD_ORI, cast.ori);
    if (!qry.exec()) {
      LOG_W("Insert cmd[%s] failed: %s", qPrintable(qry.executedQuery()), qPrintable(qry.lastError().text()));
      db.rollback();
      return FD_EXEC_FAILED;
    }
    ++succeedCnt;
  }
  if (!db.commit()) {
    LOG_W("commit failed: %s", qPrintable(db.lastError().text()));
    db.rollback();
    return FD_COMMIT_FAILED;
  }
  qry.finish();
  LOG_D("Read %d perfs out from text user input[%s] succeed", succeedCnt, qPrintable(perfsText));
  return succeedCnt;
}

QString CastBaseDb::GetImgsFieldNewValue(const QString& oriFullPath, const QString& actorName) {
  QDir castDir{oriFullPath + '/' + actorName, "", QDir::SortFlag::Name, QDir::Filter::Files};
  castDir.setNameFilters(TypeFiltersNS::IMAGE_TYPE_SET);
  if (!castDir.exists()) {
    LOG_D("cast path[%s] not exist", qPrintable(castDir.absolutePath()));
    return "";
  }
  QStringList usefullImages;
  for (const QFileInfo& imgFi: castDir.entryInfoList()) {
    const QString bn = imgFi.baseName();
    if (bn == actorName || ItemsPileCategory::IMG_PILE_NAME_PATTERN_STRICT.match(bn).hasMatch()) {
      usefullImages.push_back(imgFi.fileName());
    }
  }
  return usefullImages.join(StringTool::PERFS_VIDS_IMGS_SPLIT_CHAR);
}

CastBaseDb::TCast2OriImgs CastBaseDb::FromFileSystemStructure(const QString& imgsHostOriPath) {
  TCast2OriImgs cast2OriImgs;
  const int IMG_RELPATH_START_INDEX = imgsHostOriPath.size() + 1;  // "C:/home/to/imageHost/"   "ori/cast/cast.jpg"
  QDirIterator it{imgsHostOriPath, TypeFiltersNS::IMAGE_TYPE_SET, QDir::Filter::Files, QDirIterator::IteratorFlag::Subdirectories};
  while (it.hasNext()) {
    it.next();
    const QString imgRelativePath = it.filePath().mid(IMG_RELPATH_START_INDEX);
    const QStringList& imgPathParts = imgRelativePath.split('/');  // ori/cast/img
    const int pathSectionSize = imgPathParts.size();
    if (pathSectionSize != 3) {
      continue;
    }
    const QString& ori{imgPathParts[0]};
    const QString& castName{imgPathParts[1]};
    const QString& imgName{imgPathParts[2]};

    auto it = cast2OriImgs.find(castName);
    if (it == cast2OriImgs.end()) {
      cast2OriImgs[castName] = std::make_pair(ori, QStringList{imgName});
    } else {
      it.value().second.push_back(imgName);
    }
  }
  using namespace StringTool;
  for (auto it = cast2OriImgs.begin(); it != cast2OriImgs.end(); ++it) {
    ImgsSortNameFirst(it.value().second);
  }
  return cast2OriImgs;
}