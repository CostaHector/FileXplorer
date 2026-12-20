#include "FloatingLabelToast.h"

#include <QPainter>
#include <QMouseEvent>
#include <QCursor>
#include <QFontMetrics>
#include <QGuiApplication>
#include <QRect>
#include <QScreen>
#include <QTimer>
#include <QPointer>

FloatingLabelToast::FloatingLabelToast(QWidget* parent) : QLabel{parent} {
  // 顶层工具提示窗口: 无边框, 不抢激活, 天然浮在所属窗口之上, 可以跨任意控件复用
  setWindowFlags(Qt::ToolTip | Qt::FramelessWindowHint);
  setAttribute(Qt::WA_ShowWithoutActivating);
  setFocusPolicy(Qt::NoFocus);
  setStyleSheet(
      "QLabel {"
      "  background-color: rgba(255, 250, 180, 220);"
      "  border: 1px solid #b0a000;"
      "  padding: 2px 4px;"
      "}");
  setTextInteractionFlags(Qt::TextSelectableByMouse);
  setCursor(Qt::PointingHandCursor);
  hide();
}

FloatingLabelToast* FloatingLabelToast::instance() {
  // 无父对象: 不会被某个控件的析构带走, 也不会被它的父窗口裁剪.
  // 与 QToolTip 一样, 只允许在 GUI 线程调用.
  static QPointer<FloatingLabelToast> s_toast = nullptr;
  if (s_toast.isNull()) {
    s_toast = new FloatingLabelToast(nullptr);
    // 退出前主动销毁: 不依赖静态存储期与 QApplication 析构的先后顺序
    QObject::connect(qApp, &QCoreApplication::aboutToQuit, s_toast.data(), &QObject::deleteLater);
  }
  return s_toast.data();
}

void FloatingLabelToast::showText(const QString& msg) {
  instance()->setMessage(msg, QCursor::pos());
}

void FloatingLabelToast::showText(const QPoint& globalPos, const QString& msg) {
  instance()->setMessage(msg, globalPos);
}

void FloatingLabelToast::hideText() {
  if (FloatingLabelToast* pToast = instance()) {
    if (pToast->m_hintTimer != nullptr && pToast->m_hintTimer->isActive()) {
      pToast->m_hintTimer->stop();
    }
    pToast->hide();
  }
}

void FloatingLabelToast::setMessage(const QString& msg, const QPoint& globalPos) {
  if (msg.isEmpty()) {
    hideText();
    return;
  }

  // 每条提示只显示 3 秒, 到点自动隐藏; 连续调用只是重置计时并刷新提示内容
  if (m_hintTimer == nullptr) {
    m_hintTimer = new QTimer(this);
    m_hintTimer->setSingleShot(true);
    m_hintTimer->setInterval(3000);
    connect(m_hintTimer, &QTimer::timeout, this, &FloatingLabelToast::hide);
  }

  setText(msg);
  adjustSize();
  moveNear(globalPos);
  show();
  raise();
  restartHintTimer();
}

void FloatingLabelToast::restartHintTimer() {
  if (m_hintTimer == nullptr) {
    return;
  }
  m_hintTimer->stop();
  m_hintTimer->start();
}

namespace {
constexpr int CONTROL_BTN_SIZE = 16;
}

QRect FloatingLabelToast::closeButtonRect() const {
  return QRect(width() - CONTROL_BTN_SIZE * 1, 0, CONTROL_BTN_SIZE, CONTROL_BTN_SIZE);
}

QRect FloatingLabelToast::pinButtonRect() const {
  return QRect(width() - CONTROL_BTN_SIZE * 2, 0, CONTROL_BTN_SIZE, CONTROL_BTN_SIZE);
}

void FloatingLabelToast::paintEvent(QPaintEvent* event) {
  QLabel::paintEvent(event);   // 先让 QLabel 把背景和文字画完

  QPainter painter(this);
  painter.setRenderHint(QPainter::Antialiasing, false);   // 小方块用不着抗锯齿, 更清晰
  const QColor fillColor(QColor(0, 0, 0, 28));
  const QColor pinnedFillColor(QColor(0xbc, 0xdc, 0xfc));
  const QColor penColor(QColor(0x88, 0x78, 0x10));
  painter.setPen(penColor);

  const int inset = qMax(3, CONTROL_BTN_SIZE / 4);            // 笔画统一内缩, 不顶到方框

  // ---- 关闭按钮: X ----
  const QRect closeRect = closeButtonRect();
  painter.fillRect(closeRect, fillColor);
  painter.drawRect(closeRect.adjusted(0, 0, -1, -1));
  const QRect xr = closeRect.adjusted(inset, inset, -inset, -inset);
  painter.drawLine(xr.left(), xr.top(), xr.right(), xr.bottom());
  painter.drawLine(xr.left(), xr.bottom(), xr.right(), xr.top());

  // ---- 图钉按钮: 辅对角线 + 上/右边中点连线 ----
  const bool bPinned = (m_hintTimer != nullptr) && !m_hintTimer->isActive();
  const QRect pinRect = pinButtonRect();
  painter.fillRect(pinRect, bPinned ? pinnedFillColor : fillColor);
  // 钉住时底色变实, 笔色要同步压深, 否则图钉笔画会被吃掉
  painter.setPen(bPinned ? QColor(0x4a, 0x3c, 0x00) : penColor);
  painter.drawRect(pinRect.adjusted(0, 0, -1, -1));
  painter.setPen(bPinned ? QColor(0x4a, 0x3c, 0x00) : penColor);

  const QRect pr = pinRect.adjusted(inset, inset, -inset, -inset);
  // 针身: 辅对角线(右上 -> 左下)
  painter.drawLine(pr.right(), pr.top(), pr.left(), pr.bottom());
  // 钉帽: 上边中点 -> 右边中点, 与针身交叉形成"图钉头"
  const int midX = (pr.left() + pr.right()) / 2;
  const int midY = (pr.top() + pr.bottom()) / 2;
  painter.drawLine(midX, pr.top(), pr.right(), midY);
}

void FloatingLabelToast::mousePressEvent(QMouseEvent* event) {
  if (event->button() == Qt::LeftButton && m_hintTimer != nullptr) {
    const bool isTimerActive{m_hintTimer->isActive()};
    const QPoint pnt = event->pos();
    if (closeButtonRect().contains(pnt)) {
      // 隐藏时自动停用定时器
      hideText();
    } else if (pinButtonRect().contains(pnt)) {
      // 反转定时器状态, 停用<-->启用
      isTimerActive ? m_hintTimer->stop() : m_hintTimer->start();
      update();
    } else if (isTimerActive) {
      // 定时器启用期间(未被pin状态时) 重启定时器, 延缓超时时间
      restartHintTimer();
    }
  }
  event->accept();
  QLabel::mousePressEvent(event);
}

void FloatingLabelToast::moveNear(const QPoint& globalPos) {
  const int offset = 16;
  QPoint pos = globalPos + QPoint(offset, offset);

  QScreen* pScreen = QGuiApplication::screenAt(globalPos);
  const QRect avail = (pScreen != nullptr) ? pScreen->availableGeometry() : QGuiApplication::primaryScreen()->availableGeometry();

  // 右侧放不下就翻到鼠标左边, 下方放不下就翻到上边; 再夹一次防止越界
  if (pos.x() + width() > avail.right()) {
    pos.setX(globalPos.x() - width() - offset);
  }
  if (pos.y() + height() > avail.bottom()) {
    pos.setY(globalPos.y() - height() - offset);
  }
  pos.setX(qBound(avail.left(), pos.x(), qMax(avail.left(), avail.right() - width())));
  pos.setY(qBound(avail.top(), pos.y(), qMax(avail.top(), avail.bottom() - height())));
  move(pos);
}
