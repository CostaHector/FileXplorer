#ifndef DISKINFOTRENDVIEWER_H
#define DISKINFOTRENDVIEWER_H

#include <QDialog>
#include <QComboBox>
#include "CrystalDiskInfoOutputAnalyzer.h"

namespace QtCharts{
class QChart;
class QChartView;
class QLineSeries;
class QDateTimeAxis;
class QValueAxis;
}

class DiskInfoTrendViewer : public QDialog {
public:
  explicit DiskInfoTrendViewer(QWidget* parent = nullptr);
  QSize sizeHint() const {
    return {1024, 768};
  }
  void ScanTxtUnderAFolder(const QString& workPath);

private:
  void subscribe();
  void onSerialNumberChanged(const QString& sn);
  void onAttributeChanged();
  void onRescan();

  QStringList getAllSerialNumbers();
  QStringList getAttrListForSn(const QString& sn);
  void refreshSnList();
  void drawPlot();

  CrystalDiskInfoOutputAnalyzer m_analyzer;

  QComboBox* m_serialNumberCB = nullptr;
  QComboBox* m_attributeCB = nullptr;
  QPushButton* m_rescanBtn = nullptr;
  QString m_lastTimeUserSelectedAttribute;

  QtCharts::QChart* m_chart = nullptr;
  QtCharts::QChartView* m_chartView = nullptr;

  QtCharts::QLineSeries* m_seriesCurrent = nullptr;
  QtCharts::QLineSeries* m_seriesWorst = nullptr;
  QtCharts::QLineSeries* m_seriesThreshold = nullptr;
  QtCharts::QLineSeries* m_seriesRaw = nullptr;

  QtCharts::QDateTimeAxis* m_axisX = nullptr;
  QtCharts::QValueAxis* m_axisLeftY = nullptr;
  QtCharts::QValueAxis* m_axisRightY = nullptr;
};
#endif // DISKINFOTRENDVIEWER_H
