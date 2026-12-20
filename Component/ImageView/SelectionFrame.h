#ifndef SELECTIONFRAME_H
#define SELECTIONFRAME_H

#include <QLabel>

class QMenu;

class SelectionFrame : public QLabel {
  Q_OBJECT
public:
  explicit SelectionFrame(QWidget* parent = nullptr);

signals:
  void faceRecognizeRequested();
  void textRecognizeRequested();
  void saveRequested();
  void closeRequested();

protected:
  // 吃掉鼠标事件，避免点击框内/框外空白时触发新的框选
  void mousePressEvent(QMouseEvent*)   override {}
  void mouseMoveEvent(QMouseEvent*)    override {}
  void mouseReleaseEvent(QMouseEvent*) override {}

  void contextMenuEvent(QContextMenuEvent* e) override;
private:
  void paintEvent(QPaintEvent *event) override;

  QMenu* m_menu{nullptr};
};

#endif // SELECTIONFRAME_H
