#ifndef FLOATINGLABELTOAST_H
#define FLOATINGLABELTOAST_H

#include <QLabel>
#include <deque>

class FloatingLabelToast : public QLabel {
public:
  static void showText(const QString& msg);
  static void showText(const QPoint& globalPos, const QString& msg);
  static void hideText();

  void setMessage(const QString& msg, const QPoint& globalPos);

protected:
  void paintEvent(QPaintEvent* event) override;
  void mousePressEvent(QMouseEvent* event) override;
  void enterEvent(QEvent* e) override;
  void leaveEvent(QEvent* e) override;

private:
  explicit FloatingLabelToast(QWidget* parent = nullptr);
  static FloatingLabelToast* instance();
  QRect pinButtonRect() const;
  QRect closeButtonRect() const;
  QRect prevButtonRect() const;
  QRect lastButtonRect() const;
  QRect frontButtonRect() const;
  QRect backButtonRect() const;
  QRect bottomBarRect() const;
  bool onNavigationPressed(const QPoint& pnt);
  void showQueuedText(int index);

  void moveNear(const QPoint& globalPos);

  std::deque<QString> m_textQueue;
  int m_textQueueIndex{0};
  static constexpr int TEXT_QUEUE_POOL_SIZE{5};

  bool m_bPinned{false};
  QTimer* m_hintTimer{nullptr};
};

#endif // FLOATINGLABELTOAST_H
