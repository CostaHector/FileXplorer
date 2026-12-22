#include "CastBrowserHelper.h"
#include "DataFormatter.h"
#include "CastPsonFileHelper.h"
#include "TypeFiltersNS.h"
#include "VideoDurationGetter.h"
#include "PathTool.h"
#include "FileTool.h"
#include "DetailBrowserHelper.h"
#include "StringTool.h"
#include "ImageTool.h"

#include <QDir>
#include <QDateTime>

QString CastHtmlParts::fullHtml(bool castVideosVisisble, bool castImagesVisisble) const {
  QString fullHtmlContents;
  fullHtmlContents.reserve(12 + length() + 14);
  fullHtmlContents += "<html><body>"; // 12
  fullHtmlContents += R"(<font size="+2">)";
  fullHtmlContents += body;
  fullHtmlContents += vidPart[0].arg(castVideosVisisble ? "▼" : "▶");
  fullHtmlContents += castVideosVisisble ? vidPart[1] : "";
  fullHtmlContents += imgPart[0].arg(castImagesVisisble ? "▼" : "▶");
  fullHtmlContents += castImagesVisisble ? imgPart[1] : "";
  fullHtmlContents += R"(</font>)";
  fullHtmlContents += "</body></html>"; // 14
  return fullHtmlContents;
}

namespace CastBrowserHelper {
const QString HTML_H1_TEMPLATE{R"(<a href="file:///%1">%2</a>)"};
const QString HTML_IMG_WIDTH_TEMPLATE{R"(<a href="file:///%1"><img src="%1" alt="%2" width="%3"></a>)"};
const QString HTML_IMG_HEIGHT_TEMPLATE{R"(<a href="file:///%1"><img src="%1" alt="%2" height="%3"></a>)"};
const QString VID_LINK_TEMPLATE{R"(<a href="file:///%1" title="%1" style="cursor:pointer">&#9654;%2</a>)"};

QString GenerateSingleImageInHtml(const QString& imagePath, const QString& altText, const QSize& ICON_SIZE) {
  const auto realSize = ImageTool::GetImageDimensionPixel(imagePath);
  if (realSize.isNull()) {
    return HTML_IMG_WIDTH_TEMPLATE.arg("").arg(altText).arg(0);
  }
  if (realSize.width() * ICON_SIZE.height() >= realSize.height() * ICON_SIZE.width()) {
    int actualWidth = ICON_SIZE.width();
    return HTML_IMG_WIDTH_TEMPLATE.arg(imagePath).arg(altText).arg(actualWidth);
  } else {
    int actualHeight = ICON_SIZE.height();
    return HTML_IMG_HEIGHT_TEMPLATE.arg(imagePath).arg(altText).arg(actualHeight);
  }
}

QString GetDetailDescription(const QString& fileAbsPath, const QSize& ICON_SIZE) {
  QString fileName, extension;
  std::tie(fileName, extension) = PathTool::GetBaseNameExt(fileAbsPath);
  extension = extension.toLower();

  QString detail;
  detail.reserve(200);
  detail += QString(R"(<body>)");
  detail += QString(R"(<h1>%1</h1>)").arg(fileName);
  detail += QString(R"(<h2><font color="gray">%1</font></h2>)").arg(extension);
  const bool isFileAVideo{TypeFiltersNS::isDotExtVideo(extension)};
  if (isFileAVideo) {
    int dur = VideoDurationGetter::GetDurationFromJsonFirst(fileAbsPath);
    detail += QString(R"(<h3>Length: %1</h3>)").arg(DataFormatter::formatDurationISOMs(dur));
  }

  QString imgStr;
  if (TypeFiltersNS::isDotExtImage(extension)) {
    imgStr = QString(R"(<img src="%1" width="%2" alt="%1" />)").arg(fileAbsPath).arg(ICON_SIZE.width());
  } else {
    const QString starDotExtensionLowerCase = '*' + extension;
    imgStr = ImageTool::GetBase64PixmapForHtml(starDotExtensionLowerCase);
  }
  const QFileInfo fi{fileAbsPath};
  const qint64 filesz = FileTool::GetFileSize(fileAbsPath);
  detail += QString(R"(<h3><a href="file:///%1">%2</a></h3>)").arg(fileAbsPath, imgStr);
  detail += QString(R"(<font size="+2">)");
  detail += QString(R"(Size: %1<br/>)").arg(DataFormatter::formatFileSizeWithBytes(filesz));
  detail += QString(R"(Date created: %1<br/>)").arg(fi.lastModified().toString(Qt::ISODate));
  detail += QString(R"(Date modified: %1<br/>)").arg(fi.birthTime().toString(Qt::ISODate));
  detail += QString(R"(Full path: %1<br/>)").arg(fileAbsPath);
  if (filesz < 100 * 1024 && FileTool::IsTorrentTxtFile(fileAbsPath)) {
    bool bReadOk{false};
    QString torrentTextContents = FileTool::StringTextReader(fileAbsPath, &bReadOk);
    if (bReadOk) {
      detail += "Contents:<br/>";
      detail += torrentTextContents.replace("\n", "<br/>");
    }
  }
  detail += QString(R"(</font>)");
  detail += QString(R"(</body>)");
  return detail;
}

QString GetWindowTitleName(const QSqlRecord& record) {
  return record.value(CastDbModelField::Name).toString();
}

CastHtmlParts GetCastHtmlParts(const QSqlRecord& record, const QString& imgHost, const QSize& ICON_SIZE) {
  const QString castName{record.value(CastDbModelField::Name).toString()};
  const QString orientation{record.value(CastDbModelField::Ori).toString()};
  const QStringList& vidsLst{StringTool::GetImgsVidsListFromField(record.value(CastDbModelField::Vids).toString())};
  const QStringList& imgsLst{StringTool::GetImgsVidsListFromField(record.value(CastDbModelField::Imgs).toString())};

  static const QString CAST_BRIEF_INTRODUCTION_TEMPLATE //
      {R"(
  <table width="100%" border="0" cellspacing="0" cellpadding="10">
    <h1 style="margin:0;">%1 | %2 | %3</h1>
    <hr style="border-top:1px solid #ccc;margin:5px 0">
    <tr><td><b>Tags:</b>%4 | %5 | %6</td></tr>
  </table>

)"};
  QString htmlSrc;
  htmlSrc.reserve(CAST_BRIEF_INTRODUCTION_TEMPLATE.size() + 200);
  htmlSrc += CAST_BRIEF_INTRODUCTION_TEMPLATE                                         //
                 .arg(castName)                                                       //
                 .arg(record.value(CastDbModelField::Rate).toInt())    //
                 .arg(orientation)                                                    //
                 .arg(record.value(CastDbModelField::Tags).toString()) //
                 .arg(record.value(CastDbModelField::ALIAS).toString())  //
                 .arg(record.value(CastDbModelField::Detail).toString());

  // Videos here
  const int vidCnt{vidsLst.size()};
  QString vidsPartHead{R"(<h3 style="margin:10px 0 5px 0;">)" + DetailBrowserHelper::GetHideRelatedVideosHref(vidCnt) + "</h3>\n"};
  QString vidsPartBody;
  vidsPartBody.reserve(50 * vidCnt);
  vidsPartBody += R"(<div style="margin-top:15px;">)"
                  "\n";
  foreach (const QString vidPath, vidsLst) {
    vidsPartBody += VID_LINK_TEMPLATE.arg(vidPath, PathTool::forSearchPath(vidPath));
    vidsPartBody += "<br/>";
  }
  vidsPartBody += R"(</div>)"
                  "\n";

  // Images here
  const QString imgPrePath{imgHost + '/' + orientation + '/' + castName};
  const int imgsCnt{imgsLst.size()};
  QString imgsPartHead{R"(<h3 style="margin:10px 0 5px 0;">)" + DetailBrowserHelper::GetHideRelatedImagesHref(imgsCnt) + "</h3>\n"};
  QString imgsPartBody;
  imgsPartBody.reserve(50 * imgsCnt);
  imgsPartBody += R"(<div style="margin-top:20px;">)"
                  "\n";
  foreach (const QString imgRelPath, imgsLst) {
    imgsPartBody += GenerateSingleImageInHtml(imgPrePath + '/' + imgRelPath, imgRelPath, ICON_SIZE);
  }
  imgsPartBody += "</div>"
                  "\n";
  return {htmlSrc, {vidsPartHead, vidsPartBody}, {imgsPartHead, imgsPartBody}};
}
} // namespace CastBrowserHelper
