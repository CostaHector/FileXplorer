#include "SelectionFrame.h"
#include <QContextMenuEvent>
#include <QMenu>
#include <QAction>
#include <QPainter>

SelectionFrame::SelectionFrame(QWidget *parent) : QLabel{parent} {
  setAttribute(Qt::WA_StyledBackground, true);

  setProperty("needFloatingAndCodeFontFamilyFlag", true);
  setTextInteractionFlags(Qt::TextSelectableByMouse);

  m_menu = new QMenu{"SelectionFrameMenu", this};
  m_menu->setToolTipsVisible(true);

  if (QAction* pFaceRecognizeAction = m_menu->addAction(QIcon{":img/FACE_RECOGNIZE"}, "Identify Person")) {
    pFaceRecognizeAction->setShortcut(QKeySequence(Qt::Key_F1));
    pFaceRecognizeAction->setToolTip(QString{"<b>%1 (%2)</b><br/>Identify the person in the selection and show their name."}
                                         .arg(pFaceRecognizeAction->text(), pFaceRecognizeAction->shortcut().toString()));
    pFaceRecognizeAction->setShortcutVisibleInContextMenu(true);
    addAction(pFaceRecognizeAction);
    connect(pFaceRecognizeAction, &QAction::triggered, this, &SelectionFrame::faceRecognizeRequested);
  }

  if (QAction* pTextRecognizeAction = m_menu->addAction(QIcon{":img/TEXT_RECOGNIZE"}, "Extract Text")) {
    pTextRecognizeAction->setShortcut(QKeySequence(Qt::Key_F2));
    pTextRecognizeAction->setToolTip(QString{"<b>%1 (%2)</b><br/>Extract the text in the selection with OCR."}
                                         .arg(pTextRecognizeAction->text(), pTextRecognizeAction->shortcut().toString()));
    pTextRecognizeAction->setShortcutVisibleInContextMenu(true);
    addAction(pTextRecognizeAction);
    connect(pTextRecognizeAction, &QAction::triggered, this, &SelectionFrame::textRecognizeRequested);
  }

  if (QAction* pSaveImageRectSelection = m_menu->addAction(QIcon{":img/SAVED"}, "Save Selection")) {
    pSaveImageRectSelection->setShortcut(QKeySequence(Qt::ControlModifier | Qt::Key_S));
    pSaveImageRectSelection->setToolTip(QString{"<b>%1 (%2)</b><br/>Save the selection as an image file."}
                                            .arg(pSaveImageRectSelection->text(), pSaveImageRectSelection->shortcut().toString()));
    pSaveImageRectSelection->setShortcutVisibleInContextMenu(true);
    addAction(pSaveImageRectSelection);
    connect(pSaveImageRectSelection,  &QAction::triggered, this, &SelectionFrame::saveRequested);
  }

  QAction* pCancelImageRectSelection = m_menu->addAction(QIcon{":/FramelessWindow/TITLEBAR_CLOSE_BUTTON"}, "Cancel Selection");
  pCancelImageRectSelection->setShortcut(QKeySequence(Qt::Key_Escape));
  pCancelImageRectSelection->setToolTip(QString{"<b>%1 (%2)</b><br/>Clear the current selection."}
                                            .arg(pCancelImageRectSelection->text(), pCancelImageRectSelection->shortcut().toString()));
  pCancelImageRectSelection->setShortcutVisibleInContextMenu(true);
  addAction(pCancelImageRectSelection);
  connect(pCancelImageRectSelection, &QAction::triggered, this, &SelectionFrame::closeRequested);
}

void SelectionFrame::contextMenuEvent(QContextMenuEvent* e) {
  QPoint pnt = e->globalPos();
#ifndef RUNNING_UNIT_TESTS
  m_menu->popup(pnt);
#endif
  e->accept();
}

void SelectionFrame::paintEvent(QPaintEvent *event) {
  QPainter painter(this);
  painter.fillRect(rect(), QColor(255, 0, 0, 40));
  QLabel::paintEvent(event);
}