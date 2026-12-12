#ifndef TYPEFILTERSNS_H
#define TYPEFILTERSNS_H

#include <QStringList>
namespace TypeFiltersNS {
const QStringList AI_DUP_VIDEO_TYPE_SET = {"*.mp4", "*.m4v", "*.mov", "*.avi", "*.flv", "*.wmv", "*.mkv", "*.divx", "*.mpg", "*.mpeg", "*.ts", "*.asf", "*.mts"};
const QStringList ADD_INTO_DB_TYPE_SET = AI_DUP_VIDEO_TYPE_SET + QStringList{"*.dvd", "*.iso", "*.3gp", "*.webm"};
const QStringList VIDEO_TYPE_SET = ADD_INTO_DB_TYPE_SET + QStringList{"*.ifo", "*.vob"};
const QStringList IMAGE_TYPE_SET = {"*.jpeg", "*.jpg", "*.png", "*.tiff", "*.jfif", "*.gif", "*.webp", "*.ico", "*.svg", "*.avif"};
const QStringList JSON_TYPE_SET = {"*.json"};
const QStringList TEXT_TYPE_SET = {"*.json", "*.txt", "*.html", "*.md", "*.dat"};
const QStringList NON_BINARY_SET = {"*.json", "*.txt", "*.html", "*.md", "*.dat", "*.svg"};
const QStringList BUILTIN_COMPRESSED_TYPE_SET = {"*.qz"};
const QStringList HAR_TYPE_SET = {"*.har"};

enum SceneComponentType : char { IMG, VID, JSON, COMPRESSED, OTHER };
constexpr SceneComponentType DEFAULT_COMPONENT_TYPE{OTHER};

SceneComponentType GetTypeFromDotExtension(const QString& dotExtension, SceneComponentType defType = DEFAULT_COMPONENT_TYPE);
SceneComponentType GetTypeFromFileFullPath(const QString& fullPath, SceneComponentType defType = DEFAULT_COMPONENT_TYPE);

inline bool isDotExtVideo(const QString& dotExt) {
  return GetTypeFromDotExtension(dotExt) == VID;
}
inline bool isDotExtImage(const QString& dotExt) {
  return GetTypeFromDotExtension(dotExt) == IMG;
}
inline bool isDotExtCompressed(const QString& dotExt) {
  return GetTypeFromDotExtension(dotExt) == COMPRESSED;
}

inline bool isPathVideo(const QString& pth) {
  return GetTypeFromFileFullPath(pth) == VID;
}
inline bool isPathImage(const QString& pth) {
  return GetTypeFromFileFullPath(pth) == IMG;
}
inline bool isPathCompressed(const QString& pth) {
  return GetTypeFromFileFullPath(pth) == COMPRESSED;
}
};

#endif // TYPEFILTERSNS_H
