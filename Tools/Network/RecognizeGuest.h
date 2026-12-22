#ifndef FACE_RECOGNIZE_GUEST_H
#define FACE_RECOGNIZE_GUEST_H

#include <QJsonArray>
#include <QNetworkAccessManager>
class QPixmap;
class QLabel;

class RecognizeGuest {
public:
  static RecognizeGuest& GetInst();
  RecognizeGuest() = default;
  std::pair<bool, QString> PostRecognizeImage(const QPixmap& pixmap, int topK, bool bTextRecognize, QLabel* pRecognizeResultLabel);
  std::pair<bool, QString> PostTranslateText(const QString& text);

private:
  QString GetMatchResultStr(const QJsonObject& obj, int faceRecognizeTopK, bool bTextRecognize);
  static bool IsNeedFaceRecognize(int faceRecognizeTopK) {
    return faceRecognizeTopK > 0;
  }
  QString GetTranslateResultStr(const QJsonObject& obj);

  QNetworkAccessManager mManager;
};

#endif