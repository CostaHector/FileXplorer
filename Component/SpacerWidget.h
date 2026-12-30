#ifndef SPACERWIDGET_H
#define SPACERWIDGET_H
#include <QWidget>
#include <QAction>

namespace SpacerWidget {
inline QWidget* GetSpacerWidget(QWidget* parent = nullptr, Qt::Orientation ori = Qt::Orientation::Horizontal) {
  QWidget* pSpacerWid = new (std::nothrow) QWidget{parent};
  if (ori == Qt::Orientation::Horizontal) {
    pSpacerWid->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Preferred);
  } else if (ori == Qt::Orientation::Vertical) {
    pSpacerWid->setSizePolicy(QSizePolicy::Preferred, QSizePolicy::Expanding);
  }
  return pSpacerWid;
}
inline QAction* NewSeperatorAction(QObject* parent) {
  QAction* sep = new (std::nothrow) QAction(parent);
  sep->setSeparator(true);
  return sep;
}
}

#endif  // SPACERWIDGET_H
