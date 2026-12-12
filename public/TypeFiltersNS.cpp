#include "TypeFiltersNS.h"
#include <QHash>

namespace TypeFiltersNS {
using dotExt2ComType = QHash<QString, SceneComponentType>;

dotExt2ComType BuildDotExt2Type() {
  dotExt2ComType dot2TypeHash;
  const auto fill = [](dotExt2ComType& dot2TypeHash, const QStringList& asteriskList, SceneComponentType type) {
    for (const QString& asteriskDotType : asteriskList) {
      const QString key = asteriskDotType.mid(1).toLower();
      const auto it = dot2TypeHash.constFind(key);
      if (it != dot2TypeHash.constEnd() && it.value() != type) {
        // 同一扩展名不允许映射到多种类型
        const QString msg{QString{"Key:[%1] mapped to before[%2] and now[%3]"}.arg(key).arg(it.value()).arg(key)};
        Q_ASSERT_X(false, "BuildDotExt2Type key conflict", qPrintable(msg));
      }
      dot2TypeHash.insert(key, type);
    }
  };
  fill(dot2TypeHash, IMAGE_TYPE_SET,               IMG);
  fill(dot2TypeHash, VIDEO_TYPE_SET,               VID);
  fill(dot2TypeHash, JSON_TYPE_SET,                JSON);
  fill(dot2TypeHash, BUILTIN_COMPRESSED_TYPE_SET,  COMPRESSED);
  return dot2TypeHash;
}

SceneComponentType GetTypeFromDotExtension(const QString& dotExtension, SceneComponentType defType) {
  static const dotExt2ComType& dotExt2TypeHash = BuildDotExt2Type();
  return dotExt2TypeHash.value(dotExtension.toLower(), defType);
}

SceneComponentType GetTypeFromFileFullPath(const QString& fullPath, SceneComponentType defType) {
  const int lastIndexOfDot = fullPath.lastIndexOf('.');
  return lastIndexOfDot == -1 ? defType : GetTypeFromDotExtension(fullPath.mid(lastIndexOfDot), defType);
}

} // namespace TypeFiltersNS
