#include <QtTest/QtTest>
#include "PlainTestSuite.h"

#include "BeginToExposePrivateMember.h"
#include "RenameWidget_Standardize.h"
#include "EndToExposePrivateMember.h"
#include "StudiosManager.h"

class RenameWidget_StandardizeTest : public PlainTestSuite {
  Q_OBJECT
public:
private slots:
  void init() {
    StudiosManager::getInst().clear();
  }
  void cleanup() {
    StudiosManager::getInst().clear();
  }

  void basic_ok() {
    const QString currentPath{"/home/random_path"};
    const QStringList relNames
        {
        "marvel films.json",
        "forbes news.json",
        };
    const QStringList replaceeList{
        "marvel films",
        "forbes news",
    };

    // 没有任何规则
    const StudiosManager& studioMgr = StudiosManager::getInst();
    QCOMPARE(studioMgr.count(), 0);

    RenameWidget_Standardize renameStd;
    renameStd.init();
    renameStd.InitTextEditContent(currentPath, relNames);

    // DefaultSwitchSetting{true, false, false, false};
    QVERIFY(renameStd.m_includeRelatedCB != nullptr);
    QCOMPARE(renameStd.m_includeRelatedCB->isChecked(), false);
    QCOMPARE(renameStd.m_includeRelatedCB->isEnabled(), false);

    QCOMPARE(renameStd.m_oBaseTE->toPlainText(), "marvel films\nforbes news");
    QCOMPARE(renameStd.m_oExtTE->toPlainText(), ".json\n.json");
    QCOMPARE(renameStd.m_nBaseTE->toPlainText(), "marvel films\nforbes news");
    QCOMPARE(renameStd.m_nExtTE->toPlainText(), ".json\n.json");
  }
};

#include "RenameWidget_StandardizeTest.moc"
REGISTER_TEST(RenameWidget_StandardizeTest, false)