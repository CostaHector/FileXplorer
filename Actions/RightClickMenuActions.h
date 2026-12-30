#ifndef RIGHTCLICKMENUACTIONS_H
#define RIGHTCLICKMENUACTIONS_H

#include <QObject>
#include <QAction>
#include <QMenu>

class RightClickMenuActions : public QObject {
  Q_OBJECT
 public:
  static RightClickMenuActions& GetInst();

  QAction* _SEARCH_IN_NET_EXPLORER{nullptr};
  QAction* _SEARCH_IN_EVERYTHING{nullptr};
  QAction* _CALC_MD5_ACT{nullptr};
  QAction* _PROPERTIES{nullptr};
  QAction* _FORCE_REFRESH_FILESYSTEMMODEL{nullptr};


  QList<QAction*> m_actionsList;
private:
  explicit RightClickMenuActions(QObject *parent = nullptr);
  QMenu m_renameMenu, m_newMenu, m_copyPathMenu, m_convertMenu;
};

#endif // RIGHTCLICKMENUACTIONS_H
