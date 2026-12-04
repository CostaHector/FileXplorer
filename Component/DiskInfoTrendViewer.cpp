#include "DiskInfoTrendViewer.h"

#include <QtCharts/QChart>
#include <QtCharts/QChartView>
#include <QtCharts/QLineSeries>
#include <QtCharts/QValueAxis>
#include <QtCharts/QDateTimeAxis>
#include <QtCharts/QLegend>
#include <QtCharts/QLegendMarker>

#include <QVBoxLayout>
#include <QToolBar>
#include <QPushButton>
#include <QFont>
#include <QDateTime>
#include <QToolTip>
#include <QLabel>

DiskInfoTrendViewer::DiskInfoTrendViewer(const QString& sn2NameLF, QWidget* parent)
  : QDialog{parent},
  m_serialNumber2MountPointNameList{ParseSerialNumber2MountPointText(sn2NameLF)},
  m_serialNumber2MountPointName{m_serialNumber2MountPointNameList.cbegin(), m_serialNumber2MountPointNameList.cend()},
  m_IMPORTANT_ATTRIBUTES_LIST {
  // 总结
  "Health Status",

  // SSD 高危/健康核心
  "Critical Warning",
  "Percentage Used",
  "Available Spare",
  "Available Spare Threshold",
  "Composite Temperature",

  // HDD 坏扇、错误类（风险最高）
  "Reallocated Sectors Count",
  "Current Pending Sector Count",
  "Uncorrectable Sector Count",
  "Reported Uncorrectable Errors",
  "UltraDMA CRC Error Count",
  "Read Error Rate",
  "Seek Error Rate",
  "Write Error Rate",

  // 温度
  "Temperature",
  "Temperature Sensor 1",
  "Temperature Sensor 2",
  "Airflow Temperature",

  // 通电、负载、写入读出
  "Power-On Hours",
  "Power Cycle Count",
  "Start/Stop Count",
  "Spin-Up Time",
  "Spin Retry Count",
  "Load/Unload Cycle Count",
  "Power-off Retract Count",
  "Head Flying Hours",
  "Data Units Read",
  "Data Units Written",
  "Total Host Reads",
  "Total Host Writes",
  "Host Read Commands",
  "Host Write Commands",
  "Unsafe Shutdowns",
  "Media and Data Integrity Errors",
  "Command Timeout"
  } {

  QToolBar* topTb = new QToolBar{"SerialNumberAndAttributeSelectToolBar", this};
  topTb->setOrientation(Qt::Orientation::Horizontal);
  m_rescanBtn = new QPushButton{tr("Rescan"), this};
  topTb->addWidget(m_rescanBtn);
  topTb->addSeparator();
  auto* lbl1 = new QLabel(tr("Serial Number:"), topTb);
  topTb->addWidget(lbl1);
  m_serialNumberCB = new QComboBox(topTb);
  topTb->addWidget(m_serialNumberCB);
  topTb->addSeparator();
  auto* lbl2 = new QLabel(tr("SMART Attribute:"), topTb);
  topTb->addWidget(lbl2);
  m_attributeCB = new QComboBox(topTb);
  m_attributeCB->setSizePolicy(QSizePolicy::Policy::Expanding, QSizePolicy::Policy::Preferred);
  topTb->addWidget(m_attributeCB);

  // chart
  m_chart = new QtCharts::QChart();
  m_chart->setTitle("SMART Trend");
  m_chartView = new QtCharts::QChartView(m_chart);
  m_chartView->setRenderHint(QPainter::Antialiasing);

  QVBoxLayout* mainLayout = new QVBoxLayout{this};
  mainLayout->addWidget(topTb, 1);
  mainLayout->addWidget(m_chartView, 10);

  // 数据折线
  {
    m_seriesCurrent = new QtCharts::QLineSeries();
    m_seriesWorst = new QtCharts::QLineSeries();
    m_seriesThreshold = new QtCharts::QLineSeries();
    m_seriesRaw = new QtCharts::QLineSeries();

    m_seriesCurrent->setName("current");
    m_seriesWorst->setName("worst");
    m_seriesThreshold->setName("threshold");
    m_seriesRaw->setName("raw_value");

    m_seriesCurrent->setPointsVisible(true);
    m_seriesWorst->setPointsVisible(true);
    m_seriesThreshold->setPointsVisible(true);
    m_seriesRaw->setPointsVisible(true);

    m_seriesCurrent->setColor(QColor(31, 119, 180));
    m_seriesWorst->setColor(QColor(255, 127, 14));
    m_seriesThreshold->setColor(QColor(44, 160, 44));
    m_seriesRaw->setColor(QColor(214, 39, 40));
    m_seriesRaw->setPen(QPen(QColor(214, 39, 40), 2, Qt::DashLine));

    m_chart->addSeries(m_seriesCurrent);
    m_chart->addSeries(m_seriesWorst);
    m_chart->addSeries(m_seriesThreshold);
    m_chart->addSeries(m_seriesRaw);
  }

  // 轴线
  {
    m_axisX = new QtCharts::QDateTimeAxis();
    m_axisX->setFormat("yyyy-MM-dd HH:mm:ss");
    m_axisX->setTitleText("Time");
    m_axisX->setTickCount(6);

    m_axisLeftY = new QtCharts::QValueAxis();
    m_axisLeftY->setTitleText("Current / Worst / Threshold");
    m_axisLeftY->setLinePenColor(QColor(51, 51, 51));
    m_axisLeftY->setLabelsColor(QColor(51, 51, 51));

    m_axisRightY = new QtCharts::QValueAxis();
    m_axisRightY->setTitleText("Raw Value");
    m_axisRightY->setLinePenColor(QColor(214, 39, 40));
    m_axisRightY->setLabelsColor(QColor(214, 39, 40));

    m_chart->addAxis(m_axisX, Qt::AlignmentFlag::AlignBottom);
    m_chart->addAxis(m_axisLeftY, Qt::AlignmentFlag::AlignLeft);
    m_chart->addAxis(m_axisRightY, Qt::AlignmentFlag::AlignRight);

    m_seriesCurrent->attachAxis(m_axisX);
    m_seriesCurrent->attachAxis(m_axisLeftY);

    m_seriesWorst->attachAxis(m_axisX);
    m_seriesWorst->attachAxis(m_axisLeftY);

    m_seriesThreshold->attachAxis(m_axisX);
    m_seriesThreshold->attachAxis(m_axisLeftY);

    m_seriesRaw->attachAxis(m_axisX);
    m_seriesRaw->attachAxis(m_axisRightY);
  }

  m_chart->legend()->setShowToolTips(true);
  setWindowTitle("S.M.A.R.T Trend Viewer");
  setWindowIcon(QIcon{":/TopSideToolBar/DISK_INFO_TREND_VIEWER"});
  subscribe();
}

void DiskInfoTrendViewer::ScanTxtUnderAFolder(const QString& workPath) {
  m_analyzer.AnalyzeBatchFilesUnderPath(workPath);
  refreshSnList();
}

void DiskInfoTrendViewer::MockScanTxtUnderAFolder(QString&& workPath, Time2DiskInfoMap&& diskInfoSnaps) {
  m_analyzer.MockMembers(std::move(workPath), std::move(diskInfoSnaps));
  refreshSnList();
}

void DiskInfoTrendViewer::onRescan() {
  m_analyzer.onRescan();
  refreshSnList();
}

void DiskInfoTrendViewer::subscribe() {
  connect(m_serialNumberCB, &QComboBox::currentTextChanged, this, &DiskInfoTrendViewer::onSerialNumberChanged);
  connect(m_attributeCB, &QComboBox::currentTextChanged, this, &DiskInfoTrendViewer::onAttributeChanged);
  connect(m_rescanBtn, &QPushButton::clicked, this, &DiskInfoTrendViewer::onRescan);

  connect(m_seriesCurrent, &QtCharts::QLineSeries::hovered, this, [this](const QPointF& point, bool bShow) {
    const QString tooltip = QString("Time: %1\n"
                                    "Current: %2")
                                .arg(QDateTime::fromMSecsSinceEpoch((qint64) point.x()).toString(Qt::DateFormat::ISODate))
                                .arg((int) point.y());
    ;
    QToolTip::showText(QCursor::pos(), tooltip, m_chartView);
  });
  connect(m_seriesWorst, &QtCharts::QLineSeries::hovered, this, [this](const QPointF& point, bool bShow) {
    const QString tooltip = QString("Time: %1\n"
                                    "Worst: %2")
                                .arg(QDateTime::fromMSecsSinceEpoch((qint64) point.x()).toString(Qt::DateFormat::ISODate))
                                .arg((int) point.y());
    ;
    QToolTip::showText(QCursor::pos(), tooltip, m_chartView);
  });
  connect(m_seriesThreshold, &QtCharts::QLineSeries::hovered, this, [this](const QPointF& point, bool bShow) {
    const QString tooltip = QString("Time: %1\n"
                                    "Threshold: %2")
                                .arg(QDateTime::fromMSecsSinceEpoch((qint64) point.x()).toString(Qt::DateFormat::ISODate))
                                .arg((int) point.y());
    ;
    QToolTip::showText(QCursor::pos(), tooltip, m_chartView);
  });
  connect(m_seriesRaw, &QtCharts::QLineSeries::hovered, this, [this](const QPointF& point, bool bShow) {
    const QString tooltip = QString("Time: %1\n"
                                    "Raw: %2")
                                .arg(qPrintable(QDateTime::fromMSecsSinceEpoch((qint64) point.x()).toString(Qt::DateFormat::ISODate)))
                                .arg((int) point.y());
    QToolTip::showText(QCursor::pos(), tooltip, m_chartView);
  });

  for (QtCharts::QLegendMarker* marker : m_chart->legend()->markers()) {
    connect(marker, &QtCharts::QLegendMarker::clicked, this, [marker]() {
      QtCharts::QAbstractSeries* series = marker->series();
      if (series == nullptr) {
        return;
      }
      if (series->isVisible()) {
        // 原本可见
        series->setVisible(false);
        marker->setLabelBrush(QBrush(Qt::black));
        marker->setVisible(true);
      } else {
        // 原本不可见
        series->setVisible(true);
        marker->setLabelBrush(QBrush(Qt::gray));
      }
    });
  }
}

QStringList DiskInfoTrendViewer::getAllSerialNumbers() {
  QSet<QString> snSet;
  for (const auto& snap : m_analyzer.m_diskInfoTimeVary) {
    for (const auto& sn : snap.keys()) {
      snSet.insert(sn);
    }
  }
  QStringList lst;
  for (const auto& pr: m_serialNumber2MountPointNameList) {
    auto snIt = snSet.find(pr.first);
    if (snIt != snSet.end()) {
      lst.push_back(pr.first);
      snSet.erase(snIt);
    }
  }
  QStringList noMountPoint{snSet.cbegin(), snSet.cend()};
  noMountPoint.sort(Qt::CaseInsensitive);
  lst += noMountPoint;
  return lst;
}

QStringList DiskInfoTrendViewer::getAttrListForSn(const QString& newSerialNumber) {
  QSet<QString> attrSet;
  for (const auto& snapAtTime : m_analyzer.m_diskInfoTimeVary) {
    auto timeIt = snapAtTime.find(newSerialNumber);
    if (timeIt != snapAtTime.cend()) {
      for (const auto& attrName : timeIt.value().keys()) {
        attrSet.insert(attrName);
      }
    }
  }

  QStringList lst;
  for (const auto& attr: m_IMPORTANT_ATTRIBUTES_LIST) {
    auto snIt = attrSet.find(attr);
    if (snIt != attrSet.end()) {
      lst.push_back(attr);
      attrSet.erase(snIt);
    }
  }

  QStringList notInImportantList = attrSet.values();
  std::sort(notInImportantList.begin(), notInImportantList.end());

  lst += notInImportantList;
  return lst;
}

void DiskInfoTrendViewer::refreshSnList() {
  QString beforeSerialNumber = m_serialNumberCB->currentData().toString();
  const QStringList sns = getAllSerialNumbers();
  const int afterSelectedSerialNumberIndex{
      //
      beforeSerialNumber.isEmpty() ?      //
          (sns.isEmpty() ? -1 : 0)        // 初始状态下没有上次选择序列号时, 如果可以的化, 使用0索引处的属性, 没有则使用-1;
                                   :      //
          sns.indexOf(beforeSerialNumber) // 有上次选择序列号时, 使用上次, 没有则使用-1;
  };

  m_serialNumberCB->clear();
  for (const QString &sn : sns) {
    auto snIt = m_serialNumber2MountPointName.find(sn);
    const QString mountName {snIt != m_serialNumber2MountPointName.cend() ? snIt->second : ""};
    QString displayText;
    if (!mountName.isEmpty()) {
      displayText += mountName;
      displayText += "\t|";
    }
    displayText += sn;
    // 显示为"挂载点|序列号"
    m_serialNumberCB->addItem(displayText, sn);
  }
  m_serialNumberCB->setCurrentIndex(afterSelectedSerialNumberIndex);
}

// 切换不同设备时序列号变更
void DiskInfoTrendViewer::onSerialNumberChanged(const QString& mountPointNameAndSerialNumber) {
  const QString newSerialNumber = m_serialNumberCB->currentData().toString();

  const QString beforeSelectedAttr{m_attributeCB->currentText()};
  if (!beforeSelectedAttr.isEmpty()) {
    // 本次选中的属性合法
    m_lastTimeUserSelectedAttribute = beforeSelectedAttr;
  }

  const QStringList attrs = getAttrListForSn(newSerialNumber);
  m_attributeCB->clear();
  m_attributeCB->addItems(attrs);

  const int afterSelectedAttrIndex{
      //
      m_lastTimeUserSelectedAttribute.isEmpty() ?        //
          (attrs.isEmpty() ? -1 : 0)                     // 初始状态下没有上次选择属性时, 如果可以的化, 使用0索引处的属性, 没有则使用-1;
                                                :        //
          attrs.indexOf(m_lastTimeUserSelectedAttribute) // 有上次选择属性时, 使用上次, 没有则使用-1;
  };
  // 没有对应的属性时, m_attributeCB不要选中任何项
  m_attributeCB->setCurrentIndex(afterSelectedAttrIndex);
  drawPlot();
}

void DiskInfoTrendViewer::onAttributeChanged() {
  drawPlot();
}

void DiskInfoTrendViewer::drawPlot() {
  QString sn = m_serialNumberCB->currentData().toString();
  QString attrName = m_attributeCB->currentText();
  if (sn.isEmpty() || attrName.isEmpty()) {
    return;
  }

  m_seriesCurrent->clear();
  m_seriesWorst->clear();
  m_seriesThreshold->clear();
  m_seriesRaw->clear();

  QList<qint64> tsList;
  QList<int> curList;
  QList<int> worstList;
  QList<int> thrList;
  QList<qint64> rawList;

  QList<qint64> timestampsList = m_analyzer.m_diskInfoTimeVary.keys();
  std::sort(timestampsList.begin(), timestampsList.end());

  int leftMin{INT_MAX}, leftMax{INT_MIN};
  qint64 rightMin{LONG_LONG_MAX}, rightMax{LONG_LONG_MIN};

  for (const qint64& ts : timestampsList) {
    const SerialNumber2Property& snap = m_analyzer.m_diskInfoTimeVary[ts];
    const auto diskIt = snap.find(sn);
    if (diskIt == snap.cend()) {
      continue;
    }
    const SmartAttribute2Values& diskAttrs = diskIt.value();
    const auto attrIt = diskAttrs.find(attrName);
    if (attrIt == diskAttrs.cend()) {
      continue;
    }

    const SmartMeasurement& m = attrIt.value();
    tsList << ts;
    curList << m.current;
    worstList << m.worst;
    thrList << m.threshold;
    rawList << m.rawValue;

    if (m.current <= leftMin) {
      leftMin = m.current;
    }
    if (m.worst <= leftMin) {
      leftMin = m.worst;
    }
    if (m.threshold <= leftMin) {
      leftMin = m.threshold;
    }
    if (m.rawValue <= rightMin) {
      rightMin = m.rawValue;
    }

    if (m.current >= leftMax) {
      leftMax = m.current;
    }
    if (m.worst >= leftMax) {
      leftMax = m.worst;
    }
    if (m.threshold >= leftMax) {
      leftMax = m.threshold;
    }
    if (m.rawValue >= rightMax) {
      rightMax = m.rawValue;
    }
  }

  for (int i = 0; i < tsList.size(); ++i) {
    m_seriesCurrent->append(tsList[i], curList[i]);
    m_seriesWorst->append(tsList[i], worstList[i]);
    m_seriesThreshold->append(tsList[i], thrList[i]);
    m_seriesRaw->append(tsList[i], rawList[i]);
  }

  if (!tsList.isEmpty()) {
    const qint64 minTime = tsList.first(), maxTime = tsList.back();
    const int deltaProtect{maxTime - minTime < 1E-6 ? 1 * 60 * 60 * 1000 : 0};
    const QDateTime dtStart = QDateTime::fromMSecsSinceEpoch(tsList.first() - deltaProtect); // -1 hour
    const QDateTime dtEnd = QDateTime::fromMSecsSinceEpoch(tsList.last() + deltaProtect);    // +1 hour
    m_axisX->setRange(dtStart, dtEnd);

    static const auto setAxisRange = [](QtCharts::QValueAxis& axis, double min, double max) {
      float rawPadding{0.0};
      if (max - min <= 1E-6) {
        rawPadding = std::abs(max) < 1E-6 ? 1 : std::abs(max) * 0.05;
      } else {
        rawPadding = (max - min) * 0.05;
      }
      axis.setRange(min - rawPadding, max + rawPadding);
    };
    setAxisRange(*m_axisLeftY, leftMin, leftMax);
    setAxisRange(*m_axisRightY, rightMin, rightMax);
  }

  m_chart->setTitle(QString("Serial Number:%1 | Attribute: %2").arg(sn, attrName));
  m_chart->update();
}

std::vector<std::pair<QString, QString>> DiskInfoTrendViewer::ParseSerialNumber2MountPointText(QString rawContentLF) {
  if (rawContentLF.isEmpty()) {
    rawContentLF = R"(
// -- Centuray
PPGESX7P,W25T203
9BKA2E0L,W25T202
ZR59FVYM,W26T180
3FJ5X3ZU,F23

ZR5DDYMJ,S23
3FHH30DT,H22
3FHEP94T,G22
ZR56T9ZC,MN

3GG19NKE,F21
3FGBJKZV,G18

// -- Terrera
WR505BJB,LD2
ZR5AFXK0,F24
3WJ258JJ,LDBKP
4ZGYUW9V,F24BKP

ZR52JSQW,RK
3FHDSZXT,RKB

// -- PermanentResidentDrive
ZTA601TAB25414BV4T,ZhiTai1T
NH7890R000270P2202,Lexar4T
S5STNF0TA03763K,Samsung4T
WKD14S7X,SeagateSkyHawk8T
20Q0A0JBFDBG,Hitachi14TiB
)";
  }

  std::vector<std::pair<QString, QString>> result;
  const QStringList lines = rawContentLF.trimmed().split('\n', Qt::SkipEmptyParts);
  for (const QString &line : lines) {
    const QString trimLine = line.trimmed();
    if (trimLine.isEmpty() || trimLine.startsWith("//")) {
      continue;
    }
    const int commaPos = trimLine.indexOf(',');
    if (commaPos <= 0) {
      continue;
    }
    const QString seriallNumber = trimLine.left(commaPos).trimmed();
    const QString mountPointName = trimLine.mid(commaPos + 1).trimmed();
    result.push_back({seriallNumber, mountPointName});
  }
  return result;
}