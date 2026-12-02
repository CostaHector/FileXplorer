#ifndef VIDEOMETARECORDNORMALIZER_H
#define VIDEOMETARECORDNORMALIZER_H

#include "DuplicateVideosHelper.h"

class VideoMetaRecordNormalizer {
public:
  std::pair<int, QByteArray> NormalizeAFile(const QByteArray& rawContentsLFSperated);
  DupVidMetaInfoList ParseANormalizedFile(const QByteArray& normalizedFileContentsLFSeperated, bool bSkipDuration);
  static QString GetNormlizedFileFullPath(const QString& rawFileFullPath) {
    return rawFileFullPath + ".norm.txt";
  }
  static constexpr int RETURN_VALUE_IF_PARSE_FAILED{-1};
private:
  static std::pair<bool, DuplicateVideoMetaInfo::DVInfo> ParseALine(QString line, int groupId, int lineNo=0);
  static qint64 ParseFileSize(const QString& szString);
  static int ParseDurationToMs(const QString& durationString);
};


#endif // VIDEOMETARECORDNORMALIZER_H
