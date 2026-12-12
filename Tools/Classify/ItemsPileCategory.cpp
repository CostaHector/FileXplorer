#include "ItemsPileCategory.h"

namespace ItemsPileCategory {

int GetImageNoTimeStampPatternLength(const QString& srcFrameImgBaseName) {
  // xxxx.mp4_20260818_155313.075.jpg <- screenshot created timestamp (Pot Player)
  constexpr int POT_PLAYER_SOURCE_FRAME_FORMAT_EXAMPLE_VALID_CHAR_CNT{sizeof("_20260818_155313.075") - 1};
  const QRegularExpression POT_PLAYER_SOURCE_FRAME_NAME_PATTERN(R"(_\d{8}_\d{6}\.\d{3}$)");
  // xxxx_011050.075.jpg <- screenshot at video time=01:10:50.075 (Built In)
  constexpr int BUILT_IN_SOURCE_FRAME_FORMAT_EXAMPLE_VALID_CHAR_CNT{sizeof("_010203.567") - 1};
  const QRegularExpression BUILT_IN_SOURCE_FRAME_NAME_PATTERN(R"(_\d{6}\.\d{3}$)");

  QString ans;
  if (POT_PLAYER_SOURCE_FRAME_NAME_PATTERN.match(srcFrameImgBaseName).hasMatch()) {
    return srcFrameImgBaseName.size() - POT_PLAYER_SOURCE_FRAME_FORMAT_EXAMPLE_VALID_CHAR_CNT;
  } else if (BUILT_IN_SOURCE_FRAME_NAME_PATTERN.match(srcFrameImgBaseName).hasMatch()) {
    return srcFrameImgBaseName.size() - BUILT_IN_SOURCE_FRAME_FORMAT_EXAMPLE_VALID_CHAR_CNT;
  } else {
    return -1;
  }
}

} // namespace ItemsPileCategory
