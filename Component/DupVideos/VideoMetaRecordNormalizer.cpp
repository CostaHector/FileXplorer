#include "VideoMetaRecordNormalizer.h"
#include "PathTool.h"
#include "VideoDurationGetter.h"
#include "Logger.h"

#include <QDateTime>
#include <QFileInfo>

/*
有如下几种记录场景, 需要转成标准格式"全路径\t单位为字节的大小\t用unix时间戳表示的时长\t组id",
其中组id初始数值为1, 读取原文本文件时, 每经过一处空行, 组id++;

记录有如下几种场景(每一条记录的行尾的若存在制表符和空格则直接忽略空白字符即可):
  1. 复制自 Everything, fullPath; 1
  2. 复制自 FileSystemModel, fullPath\t000'0000'0000'0000; 2
  3. 复制自 MovieDBView, fullPath\000'0000'0000'0000\t00:00:00.000;  3
  4. 基本已废弃的扩展 fileName\tfileSize\tprePath e.g. aaa.mp4\t2.42 GiB\tD:/utorrent 3
  5. 复制自 ClickableTextBrowser搜索, 记录来自 FdBasedDbModel, fullPath\000'0000'0000'0000\t00:00:00.000\tMD5; 4
  6. 已经处理好了的, fullPath\tsizeInByte\tdurationInMs\tGroupId  4 以group_id为准而不是行号

日志记录不符合上面的场景的该行的行号和内容
*/

constexpr int VideoMetaRecordNormalizer::RETURN_VALUE_IF_PARSE_FAILED;

qint64 VideoMetaRecordNormalizer::ParseFileSize(const QString& szString) {
  // 支持 everything
  QString s = szString.trimmed();
  if (s.endsWith(" GiB")) {
    QString numStr = s.left(s.length() - (sizeof(" GiB") - 1)).trimmed();
    numStr.remove(','); // 移除千分位逗号
    bool ok = false;
    double val = numStr.toDouble(&ok);
    if (!ok) { return RETURN_VALUE_IF_PARSE_FAILED; }
    return qint64(val * 1024 * 1024 * 1024);
  } else if (s.endsWith(" MiB")) {
    QString numStr = s.left(s.length() - (sizeof(" MiB") - 1)).trimmed();
    numStr.remove(','); // 移除千分位逗号
    bool ok = false;
    double val = numStr.toDouble(&ok);
    if (!ok) { return RETURN_VALUE_IF_PARSE_FAILED; }
    return qint64(val * 1024 * 1024);
  } else if (s.endsWith(" KiB")) {
    QString numStr = s.left(s.length() - (sizeof(" KiB") - 1)).trimmed();
    numStr.remove(','); // 移除千分位逗号
    bool ok = false;
    double val = numStr.toDouble(&ok);
    if (!ok) { return RETURN_VALUE_IF_PARSE_FAILED; }
    return qint64(val * 1024);
  } else if (s.endsWith(" B")) {
    QString numStr = s.left(s.length() - (sizeof(" B") - 1)).trimmed();
    numStr.remove(','); // 移除千分位逗号
    bool ok = false;
    int val = numStr.toInt(&ok);
    if (!ok) { return RETURN_VALUE_IF_PARSE_FAILED; }
    return qint64(val);
  }else if (s.contains('\'')) {
    // 清除所有空格，再按单引号分割
    QString clean = s;
    clean.remove(' ');
    QStringList parts = clean.split('\'', Qt::SkipEmptyParts);
    if (parts.size() != 4) { return RETURN_VALUE_IF_PARSE_FAILED; }
    bool ok0{false}, ok1{false}, ok2{false}, ok3{false};
    int p0 = parts[0].toInt(&ok0);
    int p1 = parts[1].toInt(&ok1);
    int p2 = parts[2].toInt(&ok2);
    int p3 = parts[3].toInt(&ok3);
    if (!ok0 || !ok1 || !ok2 || !ok3) { return RETURN_VALUE_IF_PARSE_FAILED; }
    return ((((qint64)p0 * 1024) + p1) * 1024 + p2) * 1024 + p3;
  } else {
    bool ok{false};
    qint64 sz = s.toLongLong(&ok);
    if (!ok) { return RETURN_VALUE_IF_PARSE_FAILED; }
    return sz;
  }
  return RETURN_VALUE_IF_PARSE_FAILED;
}

int VideoMetaRecordNormalizer::ParseDurationToMs(const QString& durationString) {
  const QString& s = durationString;
  // 强制固定长度 HH:mm:ss.zzz → 一共12个字符
  if (s.length() != sizeof("HH:mm:ss.zzz") - 1) { return RETURN_VALUE_IF_PARSE_FAILED; }

  // 分隔符位置必须是 2 和 5
  if (s[2] != ':' || s[5] != ':' || s[8] != '.') { return RETURN_VALUE_IF_PARSE_FAILED; }

  bool okH{false}, okM{false}, okS{false}, okMs{false};
  int h = s.mid(0,2).toInt(&okH);
  int m = s.mid(3,2).toInt(&okM);
  int sec = s.mid(6,2).toInt(&okS);
  int ms = s.mid(9,3).toInt(&okMs);

  if (!okH || !okM || !okS || !okMs) { return RETURN_VALUE_IF_PARSE_FAILED; }

  return ((h * 60 + m) * 60 + sec) * 1000 + ms;
}

std::pair<bool, DuplicateVideoMetaInfo::DVInfo> VideoMetaRecordNormalizer::ParseALine(QString line, int groupId, int lineNo) {
  using namespace DuplicateVideoMetaInfo;
  // 不可忽略行尾空白字符
  line.replace("\\", "/");
  QStringList segList = line.split('\t', Qt::KeepEmptyParts);
  const int segCnt{segList.size()};
  if (segCnt == 0) {
    return {false, {}};
  }

  QString seg0 = segList[0];
  QString fileName;
  int fileNameSlashIndex = seg0.lastIndexOf('/');
  if (fileNameSlashIndex == -1) {
    if (segCnt == 1) {
      LOG_D("line %d May be the new name of rename operation(%s)", lineNo, qPrintable(line));
      return {false, {}};
    }
    fileName = seg0;
  } else {
    fileName = seg0.mid(fileNameSlashIndex + 1);
  }

  if (segCnt == 1) {
    // 1. 复制自 Everything, fullPath; 1
    return {true, DVInfo{fileName, 0, 0, 0, seg0, "", groupId}};
  } else if (segCnt == 2) {
    // 2. 复制自 FileSystemModel, fullPath\t000'0000'0000'0000; 2
    QString s1 = segList[1];
    qint64 sz = ParseFileSize(s1);
    return {true, DVInfo{fileName, sz, 0, 0, seg0, "", groupId}};
  } else if (segCnt == 3) {
    QString s1 = segList[1];
    qint64 sz = ParseFileSize(s1);

    QString durOrPrePath = segList[2];
    int durMs = ParseDurationToMs(durOrPrePath);
    if (durMs != -1) {
      // 3. 复制自 MovieDBView, fullPath\000'0000'0000'0000\t00:00:00.000  3
      return {true, DVInfo{fileName, sz, durMs, 0, seg0, "", groupId}};
    } else {
      // 3. 基本已废弃的扩展 fileName\tfileSize\tprePath e.g. aaa.mp4\t2.42 GiB\tD:/utorrent
      QString absPath = durOrPrePath.endsWith('/') || seg0.startsWith('/') ? durOrPrePath + seg0 : durOrPrePath + "/" + seg0;
      return {true, DVInfo{fileName, sz, 0, 0, absPath, "", groupId}};
    }

  } else if (segCnt == 4) {
    // 5. 复制自 ClickableTextBrowser搜索, 记录来自 FdBasedDbModel, fullPath\000'0000'0000'0000\t00:00:00.000\tMD5; 4
    // 6. 已经处理好了的, fullPath\tsizeInByte\tdurationInMs\tGroupId  4 以group_id为准而不是行号
    QString s1 = segList[1];
    qint64 sz = ParseFileSize(s1);

    QString s2 = segList[2];
    int durMs = ParseDurationToMs(s2);

    QString md5OrGroupId = segList[3];
    if (md5OrGroupId.isEmpty() || md5OrGroupId.size() == 32) {
      return {true, DVInfo{fileName, sz, durMs, 0, seg0, md5OrGroupId, groupId}};
    } else {
      return {true, DVInfo{fileName, sz, durMs, 0, seg0, "", md5OrGroupId.toInt()}};
    }
  }
  LOG_D("line %d Segement count: %d. Expects: [1, 4] (%s)", lineNo, segCnt, qPrintable(line));
  return {false, {}};
}

// return {-1 or error line count, outputContents}
std::pair<int, QByteArray> VideoMetaRecordNormalizer::NormalizeAFile(const QByteArray& rawContentsLFSperated) {
  QByteArray outputContents;

  int failedCnt{0};
  int groupId = 1; // 初始组id=1
  bool bLastLineNonEmpty{false};
  const QList<QByteArray> lines = rawContentsLFSperated.split('\n'); // 必须保留空行, 用于++groupId
  for (int lineNo = 0; lineNo < lines.size(); ++lineNo) {
    QString line = lines[lineNo];
    if (line.endsWith('\n')) {
      line.chop(1);
    }
    if (line.isEmpty()) {
      if (bLastLineNonEmpty) {
        ++groupId;
      }
      bLastLineNonEmpty = false;
      continue;
    }
    auto parseResult = ParseALine(line, groupId, lineNo);
    if (!parseResult.first) {
      ++failedCnt;
      continue;
    }
    const auto& info = parseResult.second;
    // 标准格式：全路径\t字节大小\t时长(ms)\t组id\n
    if (!bLastLineNonEmpty && !outputContents.isEmpty()) {
      outputContents += '\n';
    }
    outputContents += info.m_AbsPath.toUtf8();
    outputContents += '\t';
    outputContents += QString::number(info.m_Size).toUtf8();
    outputContents += '\t';
    outputContents += QString::number(info.m_Duration).toUtf8();
    outputContents += '\t';
    outputContents += info.m_Hash.toUtf8();
    outputContents += '\t';
    outputContents += QString::number(info.m_GroupId).toUtf8();
    outputContents += '\n';

    bLastLineNonEmpty = true;
  }

  return {failedCnt, outputContents};
}

DupVidMetaInfoList VideoMetaRecordNormalizer::ParseANormalizedFile(const QByteArray& normalizedFileContentsLFSeperated, bool bSkipDuration) {
  DupVidMetaInfoList lst;
  const QList<QByteArray> metaInfoList = normalizedFileContentsLFSeperated.split('\n');
  for (const QByteArray& metaInfoLineBA: metaInfoList) {
    const QList<QByteArray> line = metaInfoLineBA.split('\t');
    if (line.size() != 5) {
      continue;
    }
    // Path/Tool/aFile.mp4  0 0 Hash  1
    const QString fullPath = line[0];
    qint64 fileSize{line[1].toLongLong()};
    int duration{line[2].toInt()};
    const QString hash{line[3]};
    const int grpId{line[4].toInt()};

    const QFileInfo vidFileInfo{fullPath};
    const bool bExist{vidFileInfo.exists()};
    if (fileSize == 0 && bExist) {
      fileSize = vidFileInfo.size();
    }
    if (duration == 0 && !bSkipDuration && bExist) {
      duration = VideoDurationGetter::GetDurationFromJsonFirst(fullPath);
    }
    qint64 birthTime {bExist ? vidFileInfo.birthTime().toMSecsSinceEpoch() : 0};
    lst.push_back(DuplicateVideoMetaInfo::DVInfo{PathTool::fileName(fullPath), fileSize, duration,
                                                 birthTime, fullPath, hash, grpId});
  }
  return lst;
}