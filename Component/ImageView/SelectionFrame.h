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
  void contextMenuEvent(QContextMenuEvent* e) override;

private:
  QMenu* m_menu{nullptr};
};

#endif // SELECTIONFRAME_H
