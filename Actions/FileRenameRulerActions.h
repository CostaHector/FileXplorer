#ifndef FILERENAMERULERACTIONS_H
#define FILERENAMERULERACTIONS_H

#include <QAction>
#include <QObject>

class FileRenameRulerActions : public QObject {
  Q_OBJECT
 public:
  static FileRenameRulerActions& GetInst();

  void subscribe();

  QAction* _NAME_RULER{nullptr};

  QAction* _EDIT_STUDIOS{nullptr};
  QAction* _RELOAD_STUDIOS{nullptr};

  QAction* _EDIT_ACTORS{nullptr};
  QAction* _RELOAD_ACTORS{nullptr};

  QAction* _EDIT_ACTORS_ALIAS{nullptr};
  QAction* _RELOAD_ACTORS_ALIAS{nullptr};

  QAction* _RENAME_RULE_STAT{nullptr};

  QList<QAction*> NAME_RULES_ACTIONS_LIST;

 private:
  explicit FileRenameRulerActions(QObject* parent = nullptr);

  static bool onEditLocalFile(const QString& rel2File);

  static bool onEditStudiosListFile();
  static std::pair<int, int> onReloadStudiosListFile();

  static bool onEditActorsListFile();
  static std::pair<int, int> onReloadActorsListFile();

  static bool onEditActorsAliasListFile();
  static std::pair<int, int> onReloadActorsAliasListFile();

  static void onShowRenameRuleStatistics();
};

#endif  // FILERENAMERULERACTIONS_H
