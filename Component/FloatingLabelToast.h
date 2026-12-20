#ifndef FLOATINGLABELTOAST_H
#define FLOATINGLABELTOAST_H

#include <QLabel>

class FloatingLabelToast : public QLabel {
public:
  static void showText(const QString& msg);
  static void showText(const QPoint& globalPos, const QString& msg);
  static void hideText();

  void setMessage(const QString& msg, const QPoint& globalPos);

protected:
  void paintEvent(QPaintEvent* event) override;
  void mousePressEvent(QMouseEvent* event) override;

private:
  explicit FloatingLabelToast(QWidget* parent = nullptr);
  static FloatingLabelToast* instance();
  QRect pinButtonRect() const;
  QRect closeButtonRect() const;

  void restartHintTimer();
  void moveNear(const QPoint& globalPos);

  QTimer* m_hintTimer{nullptr};
};

#endif // FLOATINGLABELTOAST_H
