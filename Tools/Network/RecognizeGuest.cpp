#include "RecognizeGuest.h"
#include "Logger.h"
#include "FloatingLabelToast.h"

#include <QLabel>
#include <QPixmap>
#include <QBuffer>
#include <QUrl>
#include <QUrlQuery>
#include <QJsonDocument>
#include <QJsonObject>
#include <QNetworkReply>

RecognizeGuest &RecognizeGuest::GetInst() {
  static RecognizeGuest inst;
  return inst;
}

QByteArray EncodeImage(const QPixmap &pixmap, const QString& noDotSuffix="PNG") {
  QByteArray bytes;
  QBuffer buffer(&bytes);
  buffer.open(QIODevice::WriteOnly);

  // QPixmap -> QImage，转成 RGB888 去掉 alpha，避免透明区域变黑
  QImage image = pixmap.toImage().convertToFormat(QImage::Format_RGB888);
  if (!image.save(&buffer, noDotSuffix.toUtf8())) {
    return {};
  }
  return bytes;
}

// faceRecognizeTopK when <=0: no need face recognize
std::pair<bool, QString> RecognizeGuest::PostRecognizeImage(const QPixmap& pixmap, int faceRecognizeTopK, bool bTextRecognize, QLabel* pRecognizeResultLabel) {
  if (pixmap.isNull()) {
    return {false, "QPixmap is null"};
  }

  // QPixmap -> PNG
  const QByteArray imgBA{EncodeImage(pixmap, "PNG")};
  if (imgBA.isEmpty()) {
    return {false, "Image encode to png failed"};
  }

  LOG_D("Requesting image recognize...");
  const bool bNeedFaceRecognize{IsNeedFaceRecognize(faceRecognizeTopK)};

  QUrl url("http://127.0.0.1:8765/recognize");
  {
    QUrlQuery query;
    if (bNeedFaceRecognize) {
      query.addQueryItem("topK", QString::number(faceRecognizeTopK));
    }
    if (bTextRecognize) {
      query.addQueryItem("withText", QString::number(1));
    }
    url.setQuery(query);
  }

  QNetworkRequest req(url);
  req.setHeader(QNetworkRequest::ContentTypeHeader, "application/octet-stream");
  QNetworkReply *reply = mManager.post(req, imgBA);

  QObject::connect(reply, &QNetworkReply::finished, [reply, pRecognizeResultLabel, faceRecognizeTopK, bTextRecognize, this]() {
    const QByteArray data = reply->readAll();
    const QNetworkReply::NetworkError err = reply->error();
    const QString networkErrorStr = reply->errorString();
    reply->deleteLater();

    const QJsonDocument doc = QJsonDocument::fromJson(data);
    const bool bIsObj{doc.isObject()};
    if (err != QNetworkReply::NoError) {
      if (bIsObj && doc.object().contains("error")) {
        LOG_W("Error find in server reply: %s", qPrintable(doc.object().value("error").toString()));
        if (pRecognizeResultLabel != nullptr) pRecognizeResultLabel->setText("Error find in server reply");
      } else {
        LOG_W("Network error: [code:%d]%s. body:[%s]", err, qPrintable(networkErrorStr), data.constData());
        if (pRecognizeResultLabel != nullptr) pRecognizeResultLabel->setText("Network error");
      }
      return;
    }

    if (!bIsObj) {
      LOG_W("Cannot parse response: %s", data.constData());
      if (pRecognizeResultLabel != nullptr) pRecognizeResultLabel->setText("Error parse response. See detail in log");
      return;
    }

    QJsonObject obj = doc.object();
    if (obj.contains("error")) {
      LOG_W("Host return error: %s", qPrintable(obj.value("error").toString()));
      if (pRecognizeResultLabel != nullptr) pRecognizeResultLabel->setText("Error find in server reply. See detail in log");
      return;
    }

    QString matchResult = GetMatchResultStr(obj, faceRecognizeTopK, bTextRecognize);
    LOG_W("Recognize Result:%s", qPrintable(matchResult));
    if (pRecognizeResultLabel != nullptr) pRecognizeResultLabel->setText(matchResult);
  });

  return {true, ""};
}

QString RecognizeGuest::GetMatchResultStr(const QJsonObject& obj, int faceRecognizeTopK, bool bTextRecognize) {
  QString msg;
  if (IsNeedFaceRecognize(faceRecognizeTopK)) {
    QString faceResult;
    const QJsonArray faceNamesList = obj.value("faceNamesList").toArray();
    const QJsonArray similarityScoresList  = obj.value("similarityScoresList").toArray();
    if (faceNamesList.isEmpty()) {
      faceResult += "No person recognized.";
    } else if (faceNamesList.size() != similarityScoresList.size()) {
      faceResult += QString{"Inconsistent result: %1 names but %2 scores."}.arg(faceNamesList.size()).arg(similarityScoresList.size());
    } else {
      faceResult += "Rate Name\n";
      const int n = qMin(faceNamesList.size(), similarityScoresList.size());
      for (int i = 0; i < n; ++i) {
        faceResult += QString::asprintf("%.2f %s\n", similarityScoresList[i].toDouble(0), qPrintable(faceNamesList[i].toString()));
      }
    }
    msg += faceResult;
  }

  if (bTextRecognize) {
    const QString textInImage = obj.value("text").toString();
    msg += '\n';
    msg += textInImage.isEmpty() ? "No text recognized." : textInImage;
  }

  return msg;
}

std::pair<bool, QString> RecognizeGuest::PostTranslateText(const QString& text) {
  const QString sourceText = text.trimmed();
  if (sourceText.isEmpty()) {
    return {false, "Text is empty"};
  }
  LOG_D("Requesting translate...");
  QUrl url("http://127.0.0.1:8765/translate");
  QNetworkRequest req(url);
  // 正文是原始 UTF-8 文本, 与服务端 raw body decode("utf-8") 对应;
  // 不放 query 是因为句子可能含空格 / & / # / 换行, 百分号编码后又长又容易被日志截断
  req.setHeader(QNetworkRequest::ContentTypeHeader, "text/plain; charset=utf-8");
  const QByteArray body{sourceText.toUtf8()};
  QNetworkReply* reply = mManager.post(req, body);
  QObject::connect(reply, &QNetworkReply::finished, [reply, this]() {
    const QByteArray data = reply->readAll();
    // 先取错误码和错误串, 再 deleteLater: 之后访问 reply 虽然在当前函数内仍然安全, 但顺序反过来更不容易踩空
    const QNetworkReply::NetworkError err = reply->error();
    const QString networkErrorStr = reply->errorString();
    reply->deleteLater();

    const QJsonDocument doc = QJsonDocument::fromJson(data);
    const bool bIsObj{doc.isObject()};
    if (err != QNetworkReply::NoError) {
      if (bIsObj && doc.object().contains("error")) {
        LOG_W("Error find in server reply: %s", qPrintable(doc.object().value("error").toString()));
        FloatingLabelToast::showText("Error find in server reply");
      } else {
        LOG_W("Network error: [code:%d]%s. body:[%s]", err, qPrintable(networkErrorStr), data.constData());
        FloatingLabelToast::showText("Network error");
      }
      return;
    }
    if (!bIsObj) {
      LOG_W("Cannot parse response: %s", data.constData());
      FloatingLabelToast::showText("Error parse response. See detail in log");
      return;
    }
    const QJsonObject obj = doc.object();
    if (obj.contains("error")) {
      LOG_W("Host return error: %s", qPrintable(obj.value("error").toString()));
      FloatingLabelToast::showText("Error find in server reply. See detail in log");
      return;
    }
    const QString translateResult = GetTranslateResultStr(obj);
    LOG_D("Translate Result:%s", qPrintable(translateResult));
    FloatingLabelToast::showText(translateResult);
  });
  return {true, ""};
}

QString RecognizeGuest::GetTranslateResultStr(const QJsonObject& obj) {
  // 句子分支: {"translation": "..."}（可能还带 "source"，不用重复展示）
  if (obj.contains("translation")) {
    const QString translation = obj.value("translation").toString();
    return translation.isEmpty() ? QString{"No translation."} : translation;
  }

  // 单词分支: {"word","found","phonetic","pos","definition_en","translation_zh","examples":[...]}
  if (obj.contains("word")) {
    const QString word = obj.value("word").toString();

    QStringList lines;
    if (!obj.value("found").toBool(false)) {
      lines << QString{"%1 (not found)"}.arg(word);
    } else {
      // 首行: "poison ['pɒizn]"; 音标缺失时只留词头
      QString head = word;
      const QString phonetic = obj.value("phonetic").toString();
      if (!phonetic.isEmpty()) {
        head += QString{" [%1]"}.arg(phonetic);
      }
      lines << head;

      // 词性占比单独一行, 放在音标下面
      const QString pos = obj.value("pos").toString();
      if (!pos.isEmpty()) lines << pos;

      const QString defEn = obj.value("definition_en").toString();
      if (!defEn.isEmpty()) lines << defEn;
      const QString transZh = obj.value("translation_zh").toString();
      if (!transZh.isEmpty()) lines << transZh;
      const QJsonArray examples = obj.value("examples").toArray();
      for (const QJsonValue& value : examples) {
        const QString example = value.toString();
        if (!example.isEmpty()) lines << QString{"- %1"}.arg(example);
      }
    }

    return lines.join('\n');
  }

  // 兜底: 服务端以后加了新字段也不至于白屏, 直接把 JSON 摊平给人看
  return QString::fromUtf8(QJsonDocument(obj).toJson(QJsonDocument::Indented));
}