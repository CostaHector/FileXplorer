#ifndef RENAMEWIDGET_CASTELIDER_H
#define RENAMEWIDGET_CASTELIDER_H

#include "AdvanceRenamer.h"
#include <QLineEdit>

class RenameWidget_CastElider : public AdvanceRenamer {
  Q_OBJECT
public:
  using AdvanceRenamer::AdvanceRenamer;
  ~RenameWidget_CastElider();

  void initCoreName2CastListMap(QMap<QString, QStringList>& initValue) {
    m_relativeJson2CastList.swap(initValue);
  }
  void initRelatedFile2Json(QMap<QString, QString>& initValue) {
    m_relatedFile2Json.swap(initValue);
  }

private:
  void initDefaultSwitchSetting() override;
  void InitExtraCommonVariable() override;
  QToolBar* InitControlTB() override;
  void extraSubscribe() override;
  void InitExtraMemberWidget() override;
  void initExclusiveSetting() override;
  QStringList RenameCore(const QStringList& replaceeList) const override;

  bool onFullPathEndLengthChanged(const QString& maxNameLengthStr);

  static constexpr int JSON_BASENAME_LENGTH_MIN{0}, JSON_BASENAME_LENGTH_MAX{255};
  int m_fullpathLengthEndValue{0};
  QLineEdit* m_fullpathEndLengthLE{nullptr}; // full path max length
  QMap<QString, QStringList> m_relativeJson2CastList;
  QMap<QString, QString> m_relatedFile2Json;
};

#endif // RENAMEWIDGET_CASTELIDER_H
