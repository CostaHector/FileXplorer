#include "DiskInfoTrendViewer.h"

#include <QtCharts/QChart>
#include <QtCharts/QPieSeries>
#include <QtCharts/QPieSlice>
#include <QtCharts/QChartView>
#include <QtCharts/QLineSeries>
#include <QtCharts/QValueAxis>
#include <QtCharts/QDateTimeAxis>

#include <QVBoxLayout>
#include <QToolBar>
#include <QPushButton>
#include <QLabel>
#include <QFont>
#include <QDateTime>
#include <QToolTip>

DiskInfoTrendViewer::DiskInfoTrendViewer(QWidget* parent)
  : QDialog{parent} {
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
  mainLayout->addWidget(m_chartView, 5);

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

  setWindowTitle("S.M.A.R.T Trend Viewer");
  setWindowIcon(QIcon{":/TopSideToolBar/DISK_INFO_TREND_VIEWER"});
  subscribe();
}

void DiskInfoTrendViewer::ScanTxtUnderAFolder(const QString& workPath) {
  m_analyzer.AnalyzeBatchFilesUnderPath(workPath);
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
}

QStringList DiskInfoTrendViewer::getAllSerialNumbers() {
  QSet<QString> snSet;
  for (const auto& snap : m_analyzer.m_diskInfoTimeVary) {
    for (const auto& sn : snap.keys()) {
      snSet.insert(sn);
    }
  }
  QStringList lst = snSet.values();
  std::sort(lst.begin(), lst.end());
  return lst;
}

QStringList DiskInfoTrendViewer::getAttrListForSn(const QString& sn) {
  QSet<QString> attrSet;
  for (const auto& snap : m_analyzer.m_diskInfoTimeVary) {
    if (snap.contains(sn)) {
      for (const auto& attrName : snap[sn].keys()) {
        attrSet.insert(attrName);
      }
    }
  }
  QStringList lst = attrSet.values();
  std::sort(lst.begin(), lst.end());
  return lst;
}

void DiskInfoTrendViewer::refreshSnList() {
  QString beforeSerialNumber = m_serialNumberCB->currentText();

  const QStringList sns = getAllSerialNumbers();
  m_serialNumberCB->clear();
  m_serialNumberCB->addItems(sns);

  const int afterSelectedSerialNumberIndex{
      //
      beforeSerialNumber.isEmpty() ?      //
          (sns.isEmpty() ? -1 : 0)        // 初始状态下没有上次选择序列号时, 如果可以的化, 使用0索引处的属性, 没有则使用-1;
                                   :      //
          sns.indexOf(beforeSerialNumber) // 有上次选择序列号时, 使用上次, 没有则使用-1;
  };

  m_serialNumberCB->setCurrentIndex(afterSelectedSerialNumberIndex);
}

// 切换不同设备时序列号变更
void DiskInfoTrendViewer::onSerialNumberChanged(const QString& sn) {
  const QString beforeSelectedAttr{m_attributeCB->currentText()};
  if (!beforeSelectedAttr.isEmpty()) {
    // 本次选中的属性合法
    m_lastTimeUserSelectedAttribute = beforeSelectedAttr;
  }

  const QStringList attrs = getAttrListForSn(sn);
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
  QString sn = m_serialNumberCB->currentText();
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
    const Attribute2Values& diskAttrs = diskIt.value();
    const auto attrIt = diskAttrs.find(attrName);
    if (attrIt == diskAttrs.cend()) {
      continue;
    }

    const Measurement& m = attrIt.value();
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
