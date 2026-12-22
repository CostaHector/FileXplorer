#ifndef MULTIPAR2ACTIONS_H
#define MULTIPAR2ACTIONS_H

#include <QObject>
#include <QAction>

class MultiPar2Actions : public QObject {
  Q_OBJECT
public:
  static MultiPar2Actions& GetInst();
  explicit MultiPar2Actions(QObject* parent = nullptr);

  QWidget* GetCreatePar2ToolButton(QWidget* parent);

  QAction* _CREATE_PAR2_FILES_AUTOMATIC{nullptr};
  QAction* _VERIFY_IF_NEED_RECOVERY{nullptr};

signals:
  void createPar2Req(int rateOfRedundancy);

private:
  void subscribe();
  QAction* newCreatePar2Action(int rateOfRedundancy);
  bool EmitCreatePar2Req(const QAction* pCreatePar2Act);
  bool EmitCreatePar2ReqCustom();

  QAction                              //
      *_CREATE_PAR2_FILES_05{nullptr}, //
      *_CREATE_PAR2_FILES_06{nullptr}, //
      *_CREATE_PAR2_FILES_08{nullptr}, //
      *_CREATE_PAR2_FILES_10{nullptr}; //
  QActionGroup* CREATE_PAR2_AG{nullptr};

  QAction* _CREATE_PAR2_FILES_CUSTOM{nullptr};
};

#endif // MULTIPAR2ACTIONS_H
