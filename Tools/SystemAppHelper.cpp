#include "SystemAppHelper.h"
#include "NotificatorMacro.h"
#include "PathTool.h"

#include <QDesktopServices>
#include <QDir>
#include <QUrl>
#include <QFile>
#include <QProcess>

namespace {

bool isDvdDirectory(const QString& rawPath, QString& stdDvdPath) {
  if (!QFileInfo{rawPath}.isDir()) {
    return false;
  }
  if (PathTool::fileName(rawPath).compare("VIDEO_TS", Qt::CaseInsensitive) == 0) {
    stdDvdPath = rawPath;
    return true;
  }
  if (QFileInfo{PathTool::Path2Join(rawPath, "VIDEO_TS")}.isDir()) {
    stdDvdPath = PathTool::Path2Join(rawPath, "VIDEO_TS");
    return true;
  }
  return false;
}

bool getPrimaryIFOFile(const QString& stdDvdPath, QString& primaryIfoFile) {
  const QDir dvdDir{stdDvdPath, "*.ifo", QDir::SortFlag::Size, QDir::Filter::Files}; // size in descending
  if (dvdDir.count() > 0) {
    return false;
  }
  primaryIfoFile = PathTool::Path2Join(stdDvdPath, dvdDir.entryList().front());
  return true;
}

}

namespace SystemAppHelper {
bool SearchKeyword(const QString& forSearch, bool usingEverything) {
  if (usingEverything) {
    // C:\Program Files\Everything\Everything.exe -s "forSearch";
    const QString everythingExePath{R"(C:\Program Files\Everything\Everything.exe)"};
    if (!QFile::exists(everythingExePath)) {
      LOG_WARN_NP("Everthing.exe not found", everythingExePath);
      return false;
    }
    QProcess proc;
    QStringList args;
    args << "-s" << forSearch;
    proc.startDetached(everythingExePath, args);
    return proc.waitForStarted(100);
  }
  // use google by default
  QString url;
  if (!forSearch.isEmpty()) {
    static const QString HTML_URL_TEMPLATE{"https://www.google.com/search?&q=%1&udm=2"};
    static const QString HTML_URL_TEMPLATE_YANDEX{"https://yandex.ru/images/search?text=%1"};
    url = HTML_URL_TEMPLATE.arg(forSearch);
  } else {
    url = "https://www.google.com/";
  }
  if (!QDesktopServices::openUrl(QUrl{url})) {
    LOG_WARN_NP("[Failed] Cannot open URL in default browser:", url);
    return false;
  }
  LOG_OK_NP("[Ok] opened URL in default browser:", url);
  return true;
}

bool OpenPathInTerminal(const QString& folderPath) {
  const QString nativePath = QDir::toNativeSeparators(folderPath);
  QProcess process;
  QStringList args;
#ifdef _WIN32
  // start cmd /k cd /d BackSlashSeperatedPath
  process.setProgram("cmd.exe");
  args << "/c";
  args << QString(R"(start cmd /k cd /d %1)").arg(nativePath);
#else
  process.setProgram("gnome-terminal");
  args << QString("--working-directory=%1").arg(nativePath);
#endif
  process.setArguments(args);
  return process.startDetached(); // Start the process in detached mode instead of start
}

bool onPlayADir(const QString& dirPath) {
#ifdef RUNNING_UNIT_TESTS
  return true;
#endif
  QProcess process;
#ifdef _WIN32
  process.setProgram("C:/Program Files/DAUM/PotPlayer/PotPlayerMini64.exe");
#else
  process.setProgram("xdg-open");
#endif
  QString playArg{dirPath};

  QString stdDvdPath;
  if (isDvdDirectory(dirPath, stdDvdPath)) {
    QString primaryIfoFile;
    if (getPrimaryIFOFile(stdDvdPath, primaryIfoFile)) {
      playArg.swap(primaryIfoFile);
    }
  }
  process.setArguments({QDir::toNativeSeparators(playArg)});

  process.startDetached();  // Start the process in detached mode instead of start
  LOG_W("Play folder program[%s], args[%s]...", qPrintable(process.program()), qPrintable(process.arguments().join(',')));
  return true;
}

bool onShiftEnterPlayVideo(const QString& path) {
  if (!QFile::exists(path)) {
    LOG_W("path[%s] not exist skip play", qPrintable(path));
    return false;
  }
  const QFileInfo fi(path);
  if (fi.isDir()) {
    return onPlayADir(path);
  }
  LOG_W("Play file[%s]...", qPrintable(path));
  return QDesktopServices::openUrl(QUrl::fromLocalFile(path));
}

}
