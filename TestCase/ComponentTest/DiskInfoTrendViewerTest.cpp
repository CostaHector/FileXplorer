#include <QtTest/QtTest>
#include "PlainTestSuite.h"

#include "BeginToExposePrivateMember.h"
#include "DiskInfoTrendViewer.h"
#include "EndToExposePrivateMember.h"

#include <QtCharts/QChart>
#include <QtCharts/QChartView>
#include <QtCharts/QLineSeries>
#include <QtCharts/QValueAxis>
#include <QtCharts/QDateTimeAxis>
#include <QtCharts/QLegend>
#include <QtCharts/QLegendMarker>

class DiskInfoTrendViewerTest : public PlainTestSuite {
  Q_OBJECT
public:
private slots:
  void ParseSerialNumber2MountPointText_ok() {
    // 测试内容：带注释行、空行、正常映射、逗号两边空白
    QString input = R"(
// 注释一行
a  , MA
b,MB
// 另一注释
d , MD
)";

    auto result = DiskInfoTrendViewer::ParseSerialNumber2MountPointText(input);

    QCOMPARE(result.size(), 3);
    QCOMPARE(result[0].first, QString("a"));
    QCOMPARE(result[0].second, QString("MA"));
    QCOMPARE(result[1].first, QString("b"));
    QCOMPARE(result[1].second, QString("MB"));
    QCOMPARE(result[2].first, QString("d"));
    QCOMPARE(result[2].second, QString("MD"));

    // 空输入：会加载内置默认表，数量和内置列表匹配
    auto builtIn = DiskInfoTrendViewer::ParseSerialNumber2MountPointText("");
    QVERIFY(!builtIn.empty());
  }

  void MockScanTxtUnderAFolder_ok() {
    // 不要测试真实的文件读写, 这两个成员跳过测试: ScanTxtUnderAFolder, onRescan

    // 构造函数参数直接指定 serialNumber2MountPointName, 调用MockScanTxtUnderAFolder, 你可以构造方便检查结果的数据
    // 例如: 构造两个时间戳, 间隔100秒, 4个序列号a,b,c,d, 其中a和b和d有一个共同属性, c有一个唯一属性, 然后让属性的当前值, 最差值, 门限值, raw值都设定为容易分辨且不同且容易计算的值.

    // 预期1: 检查 m_serialNumberCB, 要求按照构造函数入参指定的顺序serialNumber2MountPointName, 不在参数内的放到末尾且升序
    // 预期2.1: 初始状态, m_serialNumberCB 当前要有选中, 且currentText(), currentData().toString()符合预期
    // 预期2.2: 初始状态, m_attributeCB 当前要有选中, 且currentText()符合预期
    // 预期3: m_axisX, m_axisLeftY, m_axisRightY 三者的range, 即min和max都符合预期, 不能跨度为0
    // 预期4.1: 在m_attributeCB有选中的情况下, 切换m_serialNumberCB, 要求切换后尽可能保持m_attributeCB之前的选中, 如果不可以保持(新的序列号它没有该属性), 则去除m_attributeCB的选中;
    // 预期4.2: 如果第一次切换m_serialNumberCB不可以保持, 第二次切换m_serialNumberCB可以保持时, m_attributeCB要能够保持m_attributeCB上一个有效的选中
    // 预期5.0: 在m_serialNumberCB有选中的情况下, 允许切换m_attributeCB
    // 预期6.0: 点击图例, 隐藏/显示 折线, 不变图例可见性

    // 1. 构造挂载映射文本：a,b,d 有别名；c 不在列表
    QString mappingText = R"(
a,MA
b,MB
d,MD
)";

    // 2. 构造两个快照，间隔 100 秒（毫秒）
    const qint64 t0 = 1000000;
    const qint64 t1 = 1000000 + 100 * 1000;

    auto makeMeas = [](int cur, int worst, int thr, qint64 raw) -> SmartMeasurement
    {
      return SmartMeasurement{0, cur, worst, thr, raw};
    };

    Time2DiskInfoMap snaps;
    // t0
    SerialNumber2Property snap0;
    {
      SmartAttribute2Values aAttrs;
      aAttrs["CommonAttr"] = makeMeas(10, 20, 30, 1000);
      snap0["a"] = aAttrs;

      SmartAttribute2Values bAttrs;
      bAttrs["CommonAttr"] = makeMeas(11, 21, 31, 1001);
      bAttrs["Health Status"] = makeMeas(100, 100, 80, 100);
      snap0["b"] = bAttrs;

      SmartAttribute2Values cAttrs;
      cAttrs["UniqueCAttr"] = makeMeas(12, 22, 32, 1002);
      snap0["c"] = cAttrs;

      SmartAttribute2Values dAttrs;
      dAttrs["CommonAttr"] = makeMeas(13, 23, 33, 1003);
      snap0["d"] = dAttrs;
    }
    snaps[t0] = snap0;

    // t1
    SerialNumber2Property snap1;
    {
      SmartAttribute2Values aAttrs;
      aAttrs["CommonAttr"] = makeMeas(14, 24, 34, 1004);
      snap1["a"] = aAttrs;

      SmartAttribute2Values bAttrs;
      bAttrs["CommonAttr"] = makeMeas(15, 25, 35, 1005);
      bAttrs["Health Status"] = makeMeas(92, 92, 80, 92);
      snap1["b"] = bAttrs;

      SmartAttribute2Values cAttrs;
      cAttrs["UniqueCAttr"] = makeMeas(16, 26, 36, 1006);
      snap1["c"] = cAttrs;

      SmartAttribute2Values dAttrs;
      dAttrs["CommonAttr"] = makeMeas(17, 27, 37, 1007);
      snap1["d"] = dAttrs;
    }
    snaps[t1] = snap1;

    // 3. 构造 Viewer
    DiskInfoTrendViewer viewer(mappingText);
    viewer.MockScanTxtUnderAFolder(QString(""), std::move(snaps));

    // ===== 预期1：SN 下拉顺序：映射顺序 a,b,d，后面追加不在映射的 c（升序）
    QStringList expectedSnOrder{"a", "b", "d", "c"};
    QStringList actualSnOrder;
    for (int i = 0; i < viewer.m_serialNumberCB->count(); ++i)
    {
      actualSnOrder << viewer.m_serialNumberCB->itemData(i).toString();
    }
    QCOMPARE(actualSnOrder, expectedSnOrder);

    // ===== 预期2.1：初始选中第 0 项 a
    QCOMPARE(viewer.m_serialNumberCB->currentIndex(), 0);
    QCOMPARE(viewer.m_serialNumberCB->currentText(), QString("MA\t|a")); // 有别名
    QCOMPARE(viewer.m_serialNumberCB->currentData().toString(), QString("a"));

    // ===== 预期2.2：a 的属性列表含有 CommonAttr，默认选中第 0 项
    QStringList attrsA = viewer.getAttrListForSn("a");
    QCOMPARE(attrsA, QStringList{"CommonAttr"});
    QCOMPARE(viewer.m_attributeCB->currentText(), QString("CommonAttr"));

    // ===== 预期3： 坐标轴 range 不能跨度为 0, 当前序列号a, CommonAttr属性
    {
      // X 轴：t0、t1 自动加边距，起止不等
      QVERIFY(viewer.m_axisX->min() < viewer.m_axisX->max());
      // 左 Y: 10 ~ 34 右 Y: 1000 ~ 1004
      QVERIFY(viewer.m_axisLeftY->min() < viewer.m_axisLeftY->max());
      QVERIFY(viewer.m_axisRightY->min() < viewer.m_axisRightY->max());
      QVERIFY(qAbs(viewer.m_axisLeftY->min() - (10 - (34-10)*0.05)) < 1e-6);
      QVERIFY(qAbs(viewer.m_axisLeftY->max() - (34 + (34-10)*0.05)) < 1e-6);
      QVERIFY(qAbs(viewer.m_axisRightY->min() - (1000 - (1004-1000)*0.05)) < 1e-6);
      QVERIFY(qAbs(viewer.m_axisRightY->max() - (1004 + (1004-1000)*0.05)) < 1e-6);
    }

    // ===== 预期4.1： a切换到 c：c 没有 CommonAttr → 属性清空、无选中
    // ===== 预期4.2： 再切回 b：b 存在 CommonAttr和"Health Status"重要属性, 恢复选中, 且顺序为重要属性在前
    {
      int idxC = actualSnOrder.indexOf("c");
      viewer.m_serialNumberCB->setCurrentIndex(idxC);
      QCOMPARE(viewer.m_serialNumberCB->currentText(), QString("c")); // c 没有别名
      QCOMPARE(viewer.m_serialNumberCB->currentData().toString(), QString("c"));
      QCOMPARE(viewer.m_attributeCB->currentIndex(), -1);
      // 此时 m_lastTimeUserSelectedAttribute 保留 "CommonAttr"

      int idxB = actualSnOrder.indexOf("b");
      viewer.m_serialNumberCB->setCurrentIndex(idxB);
      QCOMPARE(viewer.m_attributeCB->count(), 2);
      QCOMPARE(viewer.m_attributeCB->itemText(0), "Health Status");
      QCOMPARE(viewer.m_attributeCB->itemText(1), "CommonAttr");

      QCOMPARE(viewer.m_attributeCB->currentIndex(), 1);
      QCOMPARE(viewer.m_serialNumberCB->currentData().toString(), QString("b"));
      QCOMPARE(viewer.m_attributeCB->currentText(), QString("CommonAttr"));
    }

    // ===== 预期5.0： 序列号b, 有两个属性, 允许切换属性
    {
      QCOMPARE(viewer.m_attributeCB->currentIndex(), 1);
      viewer.m_attributeCB->setCurrentIndex(0);
      QCOMPARE(viewer.m_attributeCB->currentText(), QString("Health Status"));

      // 当前序列号b, Health Status, 属性
      // X 轴：t0、t1 自动加边距，起止不等
      QVERIFY(viewer.m_axisX->min() < viewer.m_axisX->max());
      // makeMeas(100, 100, 80, 100); makeMeas(92, 92, 80, 92);
      // 左 Y: 80 ~ 100 右 Y: 92 ~ 100
      QVERIFY(viewer.m_axisLeftY->min() < viewer.m_axisLeftY->max());
      QVERIFY(viewer.m_axisRightY->min() < viewer.m_axisRightY->max());
      QVERIFY(qAbs(viewer.m_axisLeftY->min() - (80 - (100-80)*0.05)) < 1e-6);
      QVERIFY(qAbs(viewer.m_axisLeftY->max() - (100 + (100-80)*0.05)) < 1e-6);
      QVERIFY(qAbs(viewer.m_axisRightY->min() - (92 - (100-92)*0.05)) < 1e-6);
      QVERIFY(qAbs(viewer.m_axisRightY->max() - (100 + (100-92)*0.05)) < 1e-6);
    }

    // ===== 预期6.0: 点击图例, 隐藏/显示 折线, 不变图例可见性
    for (QtCharts::QLegendMarker* marker : viewer.m_chart->legend()->markers()) {
      QtCharts::QAbstractSeries* series = marker->series();
      QVERIFY(series != nullptr);
      const  bool beforeSeriesVisible = series->isVisible();
      const bool beforeMarkerVisible = marker->isVisible();
      marker->emit QtCharts::QLegendMarker::clicked();
      QCOMPARE(series->isVisible(), !beforeSeriesVisible);
      QCOMPARE(marker->isVisible(), beforeMarkerVisible);
    }
  }

};

#include "DiskInfoTrendViewerTest.moc"
REGISTER_TEST(DiskInfoTrendViewerTest, false)