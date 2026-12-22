#include "SelectableLabel.h"
#include "ImageViewerActions.h"
#include "NotificatorMacro.h"
#include "RecognizeGuest.h"
#include "PathTool.h"

#include <QPixmap>
#include <QMouseEvent>
#include <QPainter>
#include <QPoint>
#include <QRect>
#include <QFileDialog>

SelectableLabel::SelectableLabel(QWidget* parent) : QLabel{parent} {
  mFrame = new SelectionFrame(this);
  mFrame->hide();

  connect(mFrame, &SelectionFrame::faceRecognizeRequested, this, &SelectableLabel::onFaceRecognizeRequested);
  connect(mFrame, &SelectionFrame::textRecognizeRequested, this, &SelectableLabel::onTextRecognizeRequested);
  connect(mFrame, &SelectionFrame::closeRequested, this, &SelectableLabel::cancelSelection);
  connect(mFrame, &SelectionFrame::saveRequested, this, &SelectableLabel::onSaveRequested);
}

void SelectableLabel::onSaveRequested() {
  LazyUpdateRectSelectionImage();
  if (mRectSelectedPixmap.isNull()) return;
  // call save dialog then hide rectangle select frame.
  const bool bSilentSave = ImageViewerActions::GetInst().isSilentSaveOnAutoSave();
  SaveRectSelectionImage(mRectSelectedPixmap, mBaseImageFullPath, bSilentSave);
  cancelSelection();
}

int GetFaceNameTopKValue(bool bNeedRecognizeFace) {
  return bNeedRecognizeFace ? 5 : 0;
}

void SelectableLabel::onRecognizeRequested(bool bNeedRecognizeFace, bool bNeedRecognizeText) {
  LazyUpdateRectSelectionImage();
  if (mRectSelectedPixmap.isNull()) return;
  auto& inst = RecognizeGuest::GetInst();
  const int topK = GetFaceNameTopKValue(bNeedRecognizeFace);
  inst.PostRecognizeImage(mRectSelectedPixmap, topK, bNeedRecognizeText, mFrame);
}

void SelectableLabel::onFaceRecognizeRequested() {
  onRecognizeRequested(true, false);
}

void SelectableLabel::onTextRecognizeRequested() {
  onRecognizeRequested(false, true);
}

void SelectableLabel::setSelectionEnabled(bool on) {
  mSelectionEnabled = on;
  setCursor(on ? Qt::CrossCursor : Qt::ArrowCursor);
  if (!on) {
    mIsDragging = false;
    cancelSelection();
  }
}

void SelectableLabel::cancelSelection() {
  mFrame->hide();
  mRectSelectedPixmap = QPixmap();
  update();
}

void SelectableLabel::mousePressEvent(QMouseEvent* e) {
  if (!mSelectionEnabled || e->button() != Qt::LeftButton) {
    QLabel::mousePressEvent(e);
    return;
  }

  mIsDragging = true;
  mOrigin = mCurrent = e->pos();
  update();
}

void SelectableLabel::mouseMoveEvent(QMouseEvent* e) {
  if (!mIsDragging) { QLabel::mouseMoveEvent(e); return; }
  mCurrent = e->pos();
  update();
}

void SelectableLabel::LazyUpdateRectSelectionImage() {
  if (!mIsNeedUpdateRectSelectedPixmap) {
    return;
  }
  mIsNeedUpdateRectSelectedPixmap = false;

  // 1. 获取当前显示的图（已缩放）
  const QPixmap displayPm = pixmap(Qt::ReturnByValueConstant::ReturnByValue);
  if (displayPm.isNull()) {
    return;
  }

  // 2. 尝试从原始路径加载高清原图
  QPixmap originalPm{mBaseImageFullPath};

  if (originalPm.isNull()) {
    // 如果源文件被删/移动，fallback to 缩放图裁剪
    mRectSelectedPixmap = displayPm.copy(mRelativeRect);
    return;
  }

  // 3. 计算缩放比例 (视你的缩放逻辑而定，通常是等比例的)
  const double scaleX = static_cast<double>(originalPm.width()) / displayPm.width();
  const double scaleY = static_cast<double>(originalPm.height()) / displayPm.height();

  // 4. 将显示图的选区，映射到原图的选区
  QRect originalRect{qRound(mRelativeRect.x() * scaleX),
                     qRound(mRelativeRect.y() * scaleY),
                     qRound(mRelativeRect.width() * scaleX),
                     qRound(mRelativeRect.height() * scaleY)};

  // 防止越界
  originalRect = originalRect.intersected(originalPm.rect());

  // 5. 从原图裁剪
  mRectSelectedPixmap = originalPm.copy(originalRect);
}

void SelectableLabel::mouseReleaseEvent(QMouseEvent* e) {
  if (!mIsDragging || e->button() != Qt::LeftButton) {
    QLabel::mouseReleaseEvent(e);
    return;
  }
  mIsDragging = false;          // 拖动结束
  mCurrent = e->pos();
  update();

  const QRect visualSelRect = visSelectionRect().intersected(contentsRect());

  const QRect pixRect = pixmapRectInLabel();
  const QRect selInPix = visualSelRect.intersected(pixRect);
  if (selInPix.isEmpty()) return;

  const QPixmap full = pixmap(Qt::ReturnByValueConstant::ReturnByValue);
  if (full.isNull()) return;

  mRelativeRect = selInPix.translated(-pixRect.topLeft()).intersected(QRect(QPoint(0, 0), full.size()));
  if (mRelativeRect.isEmpty()) return;
  // 需要更新裁剪结果
  mIsNeedUpdateRectSelectedPixmap = true;

  // 显示选区框
  mFrame->setGeometry(visualSelRect);
  mFrame->show();
  mFrame->raise();

  auto& inst = ImageViewerActions::GetInst();
  const bool bAutoRecognizeFace{inst.isRecognizeFaceOnSelectionComplete()};
  const bool bAutoRecognizeText{inst.isRecognizeTextOnSelectionComplete()};
  if (bAutoRecognizeFace || bAutoRecognizeText) {
    onRecognizeRequested(bAutoRecognizeFace, bAutoRecognizeText);
  }
  const bool bAutoSave{inst.isAutoSaveOnSelectionComplete()};
  if (bAutoSave) {
    onSaveRequested();
  }
}

void SelectableLabel::paintEvent(QPaintEvent* e) {
  QLabel::paintEvent(e);
  if (!mIsDragging) return;                    // 固定框由 SelectionFrame 自绘
  QPainter p(this);
  p.setPen(QPen(QColor(255, 0, 0), 1, Qt::DashLine));
  p.setBrush(QColor(255, 0, 0, 40));
  p.drawRect(visSelectionRect());
}

QRect SelectableLabel::pixmapRectInLabel() const {
  const QPixmap pm = pixmap(Qt::ReturnByValueConstant::ReturnByValue);
  if (pm.isNull()) return {};

  const QRect cr = contentsRect();
  const QSize ps = pm.size();
  if (hasScaledContents()) return cr;

  const Qt::Alignment a = alignment();
  int x = cr.x();
  if (a & Qt::AlignRight)        x = cr.right()  - ps.width()  + 1;
  else if (!(a & Qt::AlignLeft)) x = cr.x() + (cr.width()  - ps.width())  / 2;

  int y = cr.y();
  if (a & Qt::AlignBottom)       y = cr.bottom() - ps.height() + 1;
  else if (!(a & Qt::AlignTop))  y = cr.y() + (cr.height() - ps.height()) / 2;

  return QRect(QPoint(x, y), ps);
}

bool SelectableLabel::SaveRectSelectionImage(const QPixmap& rectSelectedImg, const QString& sourceImageFullPath, bool bSilentSave) {
  // 文件名：宽x高.jpg
  QString sourceImagePrepath;
  const QString sourceImageFileName = PathTool::GetPrepathAndFileName(sourceImageFullPath, sourceImagePrepath);
  if (sourceImageFileName.isEmpty()) {
    LOG_WARN_NP("Cannot save. invalid prepath", sourceImageFileName);
    return false;
  }

  QString sourceImageFileBaseName, sourceImageDotExt;
  std::tie(sourceImageFileBaseName, sourceImageDotExt) = PathTool::GetBaseNameExt(sourceImageFileName);
  if (sourceImageDotExt.size() <= 1) {
    LOG_WARN_NP("Cannot save. invalid suffix", sourceImageFileName);
    return false;
  }
  const QString dotImageFormat{sourceImageDotExt.compare(".jfif", Qt::CaseInsensitive) == 0 ? "jpeg" : sourceImageDotExt.mid(1)};

  const QSize srcSize{rectSelectedImg.size()};
  const QString dstImageFileName{QString{"%1 %2x%3%4"}
                                     .arg(sourceImageFileBaseName)
                                     .arg(srcSize.width()).arg(srcSize.height())
                                     .arg(sourceImageDotExt)};
  const QString recommendSaveToFullPath{PathTool::Path2Join(sourceImagePrepath, dstImageFileName)};

  QString actualSavedToPath;
  if (bSilentSave) {
    actualSavedToPath = recommendSaveToFullPath;
  } else {
    actualSavedToPath = QFileDialog::getSaveFileName(nullptr, "Save to", recommendSaveToFullPath, "*" + sourceImageDotExt);
    if (actualSavedToPath.isEmpty()) {
      LOG_INFO_P("Skip", "User skip save");
      return false;
    }
  }

  const bool bSavedResult{rectSelectedImg.save(actualSavedToPath, dotImageFormat.toUtf8())};
  LOG_OE_NP(bSavedResult, "Save image", actualSavedToPath);
  return bSavedResult;
}