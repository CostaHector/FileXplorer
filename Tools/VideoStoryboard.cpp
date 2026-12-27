#include "VideoStoryboard.h"
#include "PathTool.h"
#include "NotificatorMacro.h"
#include "TypeFiltersNS.h"
#include "VideoDurationGetter.h"
#include "UndoRedo.h"
#include "ImageTool.h"
#include "ItemsPileCategory.h"

#include <QDirIterator>
#include <QRegularExpression>
#include <utility>
#include <QDirIterator>
#include <QFileInfo>
#include <QDir>
#include <QPixmap>
#include <QSet>
#include <QProcess>
#include <QThread>

constexpr int VideoStoryboard::SAMPLE_PERIOD_MIN; // [1, 300)

bool VideoStoryboard::IsDimensionXValid(int dimensionX) {
  static constexpr int DIMENSION_X_MIN{1}, DIMENSION_X_MAX{10 + 1}; // [1, 10+1)
  return DIMENSION_X_MIN <= dimensionX && dimensionX <= DIMENSION_X_MAX;
}

bool VideoStoryboard::IsDimensionYValid(int dimensionY) {
  static constexpr int DIMENSION_Y_MIN{1}, DIMENSION_Y_MAX{10 + 1}; // [1, 10+1)
  return DIMENSION_Y_MIN <= dimensionY && dimensionY <= DIMENSION_Y_MAX;
}

bool VideoStoryboard::IsWidthPixelAllowed(int widthPixel) {
  static const QSet<int> mAllowedPixelSet{360, 480, 720, 1080};
  return mAllowedPixelSet.contains(widthPixel);
}

bool VideoStoryboard::IsSamplePeriodAllowed(int samplePeriod) {
  return samplePeriod >= SAMPLE_PERIOD_MIN;
}

bool VideoStoryboard::CheckParameters(int dimensionX, int dimensionY, int widthPixel) {
  if (!IsDimensionXValid(dimensionX)) {
    LOG_INFO_P("Dimension of row invalid", "%d", dimensionX);
    return false;
  }
  if (!IsDimensionYValid(dimensionY)) {
    LOG_INFO_P("Dimension of column invalid", "%d", dimensionY);
    return false;
  }
  if (!IsWidthPixelAllowed(widthPixel)) {
    LOG_INFO_P("images width invalid", "%d", widthPixel);
    return false;
  }
  return true;
}

VideoStoryboard::VideoStoryboard(bool skipIfImgAlreadyExist) //
  : mSkipImageIfAlreadyExist{skipIfImgAlreadyExist}                //
{}

bool VideoStoryboard::IsImageAnThumbnail(const QString& imgAbsPath) {
  QString imgBaseName;
  QString ext;
  std::tie(imgBaseName, ext) = PathTool::GetBaseNameExt(imgAbsPath);
  if (!TypeFiltersNS::isDotExtImage(ext)) { // not an image
    return false;
  }
  if (!IsImageNameLooksLikeThumbnail(imgBaseName)) { // name not like
    return false;
  }
  QFileInfo fi{imgAbsPath};
  if (!fi.isFile()) {
    return false;
  }
  static constexpr int IMG_LARGEST_SIZE = 5 * 1024 * 1024; // 5MiB
  if (fi.size() > IMG_LARGEST_SIZE) {                      // images too large
    return false;
  }
  return true;
}

bool VideoStoryboard::IsImageNameLooksLikeThumbnail(const QString& imgBaseName) {
  static const QRegularExpression THUMBNAIL_TWODIGIT_PATTERN{R"( \d\d$)"};
  QRegularExpressionMatch ret;
  if (!(ret = THUMBNAIL_TWODIGIT_PATTERN.match(imgBaseName)).hasMatch()) {
    return false;
  }
  // " ab" <==> row-by-column
  int row = -1;
  int column = -1;
  std::tie(row, column) = GetThumbnailDimension(imgBaseName);
  if (!IsDimensionXValid(row) || !IsDimensionXValid(column)) { // 0x, x0, row>=9 or column>=9
    return false;
  }
  if (row == 1) { // 1x -> false
    return false;
  }
  if (column == 1) { // 21, 31, 41, 51, ..., 81 -> true
    return true;
  }
  if (row == column) { // square 22,33,44,55,66,77,88
    return true;
  }
  return false;
}

bool VideoStoryboard::AutoRenameVideoSourceFrame(const QString& path) const {
  QHash<QString, QStringList> sourceFrames;
  QDirIterator it{path, {"*.jpg"}, QDir::Filter::Files, QDirIterator::IteratorFlag::Subdirectories};
  while (it.hasNext()) {
    it.next();
    const QString srcFrameImgName = it.fileName();
    // a.mp4_20260818_155313.075.jpg    a_000000.325.jpg
    QString imageBaseName = PathTool::GetBaseName(srcFrameImgName);
    // a.mp4_20260818_155313.075        a_000000.325
    int vidFileLength = ItemsPileCategory::GetImageNoTimeStampPatternLength(imageBaseName);
    if (vidFileLength < 0) {
      continue;
    }
    const QString vidFileName = imageBaseName.left(vidFileLength);
    // a.mp4                            a
    const QString srcFrameVidName{TypeFiltersNS::isPathVideo(vidFileName) ? PathTool::GetBaseName(vidFileName) : vidFileName};
    sourceFrames[srcFrameVidName].push_back(it.filePath());
  }
  if (sourceFrames.isEmpty()) {
    return true;
  }

  using namespace FileOperatorType;
  BATCH_COMMAND_LIST_TYPE cmds;

  for (auto it = sourceFrames.cbegin(); it != sourceFrames.cend(); ++it) {
    const QString& vidNameWithoutExtension = it.key();
    const QStringList& srcFrameImages = it.value();
    int startNo = 0;
    QString srcFramePrePath, srcFrameImageName;
    QString newName;
    for (const QString& srcFrameImg: srcFrameImages) {
      srcFrameImageName = PathTool::GetPrepathAndFileName(srcFrameImg, srcFramePrePath);
      do  {
        newName = vidNameWithoutExtension + " " + QString::number(startNo) + ".jpg";
        ++startNo;
      } while (QFile::exists(PathTool::Path2Join(srcFramePrePath, newName)));
      cmds.push_back(ACMD::GetInstRENAME(srcFramePrePath, srcFrameImageName, newName));
    }
  }
  if (cmds.isEmpty()) {
    return true;
  }
  auto& undoRedo = UndoRedo::GetInst();
  return undoRedo.Do(cmds);
}


bool VideoStoryboard::AutoRenameVideoStoryboards(const QString& path) const {
  using namespace FileOperatorType;
  BATCH_COMMAND_LIST_TYPE cmds;

  QDirIterator it{path, TypeFiltersNS::IMAGE_TYPE_SET, QDir::Filter::Files, QDirIterator::IteratorFlag::Subdirectories};

  QString directFolderPath;
  QString oldImgPath, oldImgName;
  QString correspondFile, imgDotExt;
  QString vidBaseName, vidDotext;
  while (it.hasNext()) {
    oldImgPath = it.next();                                                              // "path/to/Michael Fassbender.mp4.jpg
    std::tie(correspondFile, imgDotExt) = PathTool::GetBaseNameExt(oldImgPath);          // ("Michael Fassbender.mp4", ".jpg")
    std::tie(vidBaseName, vidDotext) = PathTool::GetBaseNameExt(correspondFile);         // ("Michael Fassbender", ".mp4")
    vidDotext = vidDotext.toLower();                                                     // ".mp4"
    directFolderPath = oldImgPath.chopped(1 + correspondFile.size() + imgDotExt.size()); // "path/to"
    oldImgName = oldImgPath.mid(directFolderPath.size() + 1);                            // "Michael Fassbender.mp4.jpg"
    if (!TypeFiltersNS::isDotExtVideo(vidDotext)) {
      continue;
    }

    QDir dir{directFolderPath};
    if (!dir.exists(correspondFile)) {                                                   // no corresponding file "Michael Fassbender.mp4"
      continue;
    }

    const QSize imgPixelSize = ImageTool::GetImageDimensionPixel(oldImgPath);
    const int imgWidth = imgPixelSize.width(), imgHeight = imgPixelSize.height();
    if (!(imgWidth % 360 == 0 || imgWidth % 480 == 0)) {
      // Only Allowed: (width=360k or 480k)
      continue;
    }
    const int gridRowCnt{ imgWidth % 720 == 0 ? imgWidth / 720 : (imgWidth % 480 == 0 ? imgWidth / 480 : imgWidth / 360) };
    if (!(imgHeight % gridRowCnt == 0)) {
      continue;
    }
    // newImageName = vidBaseName + " 33" + imgDotExt
    vidBaseName += QString::asprintf(" %d%d", gridRowCnt, gridRowCnt);
    vidBaseName += imgDotExt;
    if (dir.exists(vidBaseName)) {
      if (mSkipImageIfAlreadyExist) {
        LOG_D("newImageName occupied[%s] skip it", qPrintable(vidBaseName));
        continue;
      }
#ifdef RUNNING_UNIT_TESTS
      // 测试环境下, 直接删除
      cmds.push_back(ACMD::GetInstRMFILE(directFolderPath, vidBaseName));
#else
      // 生产环境下, 回收
      cmds.push_back(ACMD::GetInstMOVETOTRASH(directFolderPath, vidBaseName));
#endif
    }
    cmds.push_back(ACMD::GetInstRENAME(directFolderPath, oldImgName, vidBaseName));
  }
  if (cmds.isEmpty()) {
    return true;
  }
  auto& undoRedo = UndoRedo::GetInst();
  return undoRedo.Do(cmds);
}

int VideoStoryboard::Create(const QStringList& files, int dimensionX, int dimensionY, int widthPx, const bool isJpg) const {
  if (files.isEmpty()) {
    return 0;
  }
  if (!CheckParameters(dimensionX, dimensionY, widthPx)) {
    return -1;
  }
  VideoDurationGetter mi;
  if (!mi.StartToGet()) {
    return -1;
  }

  const QString imgThumbnailSuffix{QString::asprintf(" %d%d.%s", dimensionX, dimensionY, (isJpg ? "jpg" : "png"))};
  const QString ffmpegExePath{"ffmpeg"};

  int succeedCnt{0};
  const int threadCount = QThread::idealThreadCount(); // 获取CPU核心数

  for (const QString& pth : files) {
    const QFileInfo fi{pth};
    if (!fi.isFile()) {
      continue;
    }
    const QString& ext = fi.suffix();
    if (!TypeFiltersNS::isDotExtVideo("." + ext)) {
      continue;
    }
#ifndef RUNNING_UNIT_TESTS
    if (fi.size() < 5 * 1024 * 1024) { // skip: if file size under 50 MiB
      LOG_D("Skip file[%s] size under threshold", qPrintable(pth));
      continue;
    }
#endif
    const QString vidPath = PathTool::sysPath(pth);
    const QString vidBaseName = pth.left(pth.size() - ext.size() - 1);
    const QString path2imgBaseName = PathTool::sysPath(vidBaseName) + imgThumbnailSuffix;
    if (mSkipImageIfAlreadyExist && QFile::exists(path2imgBaseName)) { // skip if name xx.jpg already exist
      LOG_D("Skip file[%s] thumbnail already exist", qPrintable(pth));
      continue;
    }

    const int dur = VideoDurationGetter::GetLengthQuickStatic(mi, pth);                // unit: ms
    int timePeriod = dur / dimensionX / dimensionY / 1000; // unit: second
#ifdef RUNNING_UNIT_TESTS
    const double startTime = 0;
#else
    if (!IsSamplePeriodAllowed(timePeriod)) { // skip: if duration under 1 second
      LOG_D("Skip file[%s] duration under threshold", qPrintable(pth));
      continue;
    }
    if (dimensionX == dimensionY && dimensionX == 1 && timePeriod > 5) {
      timePeriod = 5; // speed up
    }
    const double startTime = std::max(5.0, dur / 1000.0 * 0.01); // skip first 5 seconds, or 1%
#endif

    // 构建FFmpeg命令参数列表
    QStringList ffmpegArgs;
    ffmpegArgs.reserve(20);
    ffmpegArgs << "-y" << "-loglevel" << "error";
    ffmpegArgs << "-threads" << QString::number(threadCount);
    // ffmpegArgs << "-hwaccel" << "auto" << "-noaccurate_seek"; // best coverage
    ffmpegArgs << "-ss" << QString::number(startTime);        // 智能定位
    ffmpegArgs << "-i" << vidPath;                            // 输入文件

    // 构建滤镜参数
    QString filter{QString::asprintf(
        // "select='key',"
        "fps=1/%d,"
        "scale=%d:-1,"
        "tile=%dx%d:margin=0:padding=0",
        timePeriod, widthPx, dimensionY, dimensionX)};
    ffmpegArgs << "-vf" << filter;
    ffmpegArgs << "-frames:v" << "1";
    if (isJpg) {
      ffmpegArgs << "-q:v" << "3";
    }

    ffmpegArgs << path2imgBaseName; // 输出文件
    // 使用推荐的start()重载
    QProcess ffmpegProcess;
    ffmpegProcess.start(ffmpegExePath, ffmpegArgs);

    // 智能超时设置
    const int timeoutMs = std::min(dur + 30000, 300000);
    if (!ffmpegProcess.waitForFinished(timeoutMs)) {
      LOG_W("FFmpeg timeout for video[%s] after %d ms", qPrintable(vidPath), timeoutMs);
      ffmpegProcess.kill();
      continue;
    }
    if (ffmpegProcess.exitCode() != 0) {
      const QString errorOutput = QString::fromLocal8Bit(ffmpegProcess.readAllStandardError());
      LOG_W("Create thumbnail image for video[%s] failed with command: %s\nError: %s",
            qPrintable(vidPath),
            qPrintable(ffmpegExePath + " " + ffmpegArgs.join(" ")),
            qPrintable(errorOutput));
      continue;
    }
    ++succeedCnt;
  }
  return succeedCnt;
}

std::pair<int, int> VideoStoryboard::GetThumbnailDimension(const QString& imgBaseName) {
  if (imgBaseName.size() < 2) {
    return {-1, -1};
  }
  int row = imgBaseName[imgBaseName.size() - 2].digitValue();
  int column = imgBaseName[imgBaseName.size() - 1].digitValue();
  return {row, column};
}

int VideoStoryboard::ExtractFrames(const QString& rootPath, int beg, int end) const {
  mErrImg.clear();
  mExtractImagesCnt = 0;
  mRewriteImagesCnt = 0;
  if (beg < 0 || beg >= end) {
    LOG_W("image index range [%d, %d) is invalid", beg, end);
    return -1;
  }
  if (!QFileInfo(rootPath).isDir()) {
    LOG_W("image rootpath[%s] is not a directory", qPrintable(rootPath));
    return -1;
  }
  QDirIterator it{rootPath, TypeFiltersNS::IMAGE_TYPE_SET, QDir::Filter::Files, QDirIterator::IteratorFlag::Subdirectories};
  while (it.hasNext()) {
    const QString imgAbsPath = it.next();
    if (!IsImageAnThumbnail(imgAbsPath)) {
      continue;
    }

    QString thumbnailImgBaseName;
    QString ext;
    // e.g., imgAbsPath="an image 44.jpeg"
    // thumbnailImgBaseName = "an image 44", ext=".jpeg", ImgBaseName = "an image"
    std::tie(thumbnailImgBaseName, ext) = PathTool::GetBaseNameExt(imgAbsPath);
    const QString ImgBaseName = thumbnailImgBaseName.chopped(3); // "an image"

    // get thumbnail dimension by file name last 3 charactor
    int row{-1}, column{-1};
    std::tie(row, column) = GetThumbnailDimension(thumbnailImgBaseName);
    const int imgsCntIntThumbnail = row * column;
    const int endIndex = std::min(end, imgsCntIntThumbnail);
    if (beg >= endIndex) {
      continue;
    }
    QPixmap pixmap{imgAbsPath};
    const int wPixels = pixmap.width(), hPixels = pixmap.height();
    if (wPixels % row != 0 || hPixels % column != 0) {
      LOG_D("thumbnail[%s] %d-by-%d pixels cannot be seperated into %d x %d screenshot", //
            qPrintable(imgAbsPath),
            wPixels,
            hPixels,
            row,
            column);
      continue;
    }
    const int eachImgWidth{wPixels / row}, eachImgHeight{hPixels / column};
    if (!IsWidthPixelAllowed(eachImgWidth)) {
      continue;
    }

    QString imgAbsolutePthTemplate = PathTool::absolutePath(imgAbsPath);
    imgAbsolutePthTemplate += '/';
    imgAbsolutePthTemplate += ImgBaseName;
    imgAbsolutePthTemplate += ' ';
    imgAbsolutePthTemplate += "%1";
    imgAbsolutePthTemplate += ext;

    for (int imgInd = beg; imgInd < endIndex; ++imgInd) {
      int iRow = imgInd / column;
      int jColumn = imgInd % column;
      int x = iRow * eachImgWidth;
      int y = jColumn * eachImgHeight;

      const QString newImgAbsPth = imgAbsolutePthTemplate.arg(imgInd);
      if (QFile::exists(newImgAbsPth)) {
        if (mSkipImageIfAlreadyExist) {
          continue;
        }
        ++mRewriteImagesCnt;
        LOG_W("Rewrite image[%s]", qPrintable(newImgAbsPth));
        mErrImg << QString("Rewrite image[%1]\n").arg(newImgAbsPth);
      }
      QPixmap newPixmap = pixmap.copy(x, y, eachImgWidth, eachImgHeight);
      if (!newPixmap.save(newImgAbsPth)) {
        LOG_C("Save image failed[%s]", qPrintable(newImgAbsPth));
        mErrImg << QString("Save image failed[%1]\n").arg(newImgAbsPth);
        continue;
      }
      ++mExtractImagesCnt;
    }
  }
  return mExtractImagesCnt;
}
