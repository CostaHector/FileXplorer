#ifndef SYSTEMAPPHELPER_H
#define SYSTEMAPPHELPER_H

#include <QString>

namespace SystemAppHelper {
bool SearchKeyword(const QString& keywords, bool usingEverything);
bool OpenPathInTerminal(const QString& folderPath);

bool onPlayADir(const QString& dirPath);
bool onShiftEnterPlayVideo(const QString& path);
};

#endif // SYSTEMAPPHELPER_H
