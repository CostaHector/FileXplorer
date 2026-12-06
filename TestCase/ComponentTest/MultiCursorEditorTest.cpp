#include <QtTest/QtTest>
#include "PlainTestSuite.h"

#include "BeginToExposePrivateMember.h"
#include "MultiCursorEditor.h"
#include "EndToExposePrivateMember.h"

#include <QLabel>

bool checkPositionInBlock(const MultiCursorEditor& mce, int expMainTextCursorPos, const QList<int>& expExtraTestCursorList) {
  if (mce.m_extraCursors.size() != expExtraTestCursorList.size()) {
    return false;
  }
  if (mce.textCursor().positionInBlock() != expMainTextCursorPos) {
    return false;
  }
  for (int i = 0; i < expExtraTestCursorList.size(); ++i) {
    if (mce.m_extraCursors[i].positionInBlock() != expExtraTestCursorList[i]) {
      return false;
    }
  }
  return true;
};


class MultiCursorEditorTest : public PlainTestSuite {
  Q_OBJECT
public:
private slots:

  // 常规功能, 在首尾位置删除元素
  void default_ok() {
    // 初始时无提示
    MultiCursorEditor mce;
    QVERIFY(mce.m_hintLabel != nullptr);
    QVERIFY(mce.m_hintTimer != nullptr);
    QCOMPARE(mce.m_hintTimer->isActive(), false);
    QCOMPARE(mce.m_altDragActive, false);
    QCOMPARE(mce.m_altDragStartPos.isNull(), true);

    mce.setPlainText("Hello world!\n"
                     "Nice to meet you!\n"
                     "Bye\n");

    QString initialText = mce.toPlainText();
    QCOMPARE(initialText, "Hello world!\n"
                          "Nice to meet you!\n"
                          "Bye\n");

    // 直接设置光标在最开始部分, 预期:删除按键先删除'H'
    QCOMPARE(mce.textCursor().position(), 0);
    QKeyEvent deleteHEvent(QEvent::KeyPress, Qt::Key_Delete, Qt::NoModifier);
    mce.keyPressEvent(&deleteHEvent);
    QCOMPARE(mce.toPlainText(), "ello world!\n"
                                "Nice to meet you!\n"
                                "Bye\n");

    // 直接设置光标在最末尾部分, 预期:删除按键先删除'\n', 再删除'e'
    QTextCursor cursor = mce.textCursor();
    cursor.movePosition(QTextCursor::End);
    mce.setTextCursor(cursor);
    QCOMPARE(mce.textCursor().position(), (sizeof("ello world!\n"
                                                  "Nice to meet you!\n"
                                                  "Bye\n") - 1));


    QKeyEvent backspaceEvent(QEvent::KeyPress, Qt::Key_Backspace, Qt::NoModifier);
    mce.keyPressEvent(&backspaceEvent);
    mce.keyPressEvent(&backspaceEvent);
    QCOMPARE(mce.toPlainText(), "ello world!\n"
                                "Nice to meet you!\n"
                                "By");

    QCOMPARE(mce.textCursor().position(), (sizeof("ello world!\n"
                                                  "Nice to meet you!\n"
                                                  "By") - 1));

    QCOMPARE(mce.m_extraCursors.isEmpty(), true);

    // 按下Escape, 清理了0个多行光标， 事件在子类内不显式接受， 冒泡给上一层
    QKeyEvent escapeEvent(QEvent::KeyPress, Qt::Key_Escape, Qt::NoModifier);
    escapeEvent.setAccepted(false);
    mce.keyPressEvent(&escapeEvent);
    QCOMPARE(escapeEvent.isAccepted(), false);
  }

  // Alt+鼠标左键按住拖动触发, 多行选择模式基础功能(可见字符输入, 删除左侧右侧, 撤销, 重做)
  void visible_ascii_delete_backspace_undo_redo_escape_ok() {
    const QString plainText{"0123456789f();\n"
                            "987654321g();\n"
                            "000111222h();\n"};

    MultiCursorEditor mce;

    mce.setPlainText(plainText);
    QString initialText = mce.toPlainText();
    QCOMPARE(initialText, plainText);
    QCOMPARE(mce.textCursor().position(), 0);

    // 获取第1行和第3行行首的坐标
    QTextCursor cursor = mce.textCursor();
    cursor.movePosition(QTextCursor::Start);
    QRect firstLineRect = mce.cursorRect(cursor);
    QPoint firstPos = firstLineRect.center();

    cursor.movePosition(QTextCursor::Down);
    cursor.movePosition(QTextCursor::Down);
    cursor.movePosition(QTextCursor::StartOfLine);
    QRect line3rdRect = mce.cursorRect(cursor);
    QPoint pos3rd = line3rdRect.center();

    // 按下Alt不放， 鼠标左键按在首行首列前不放, 垂直向下拖动到第3行, 预期同时选中了前3行（额外光标数=2）
    QCOMPARE(mce.m_altDragActive, false);
    // 按下Alt键进入"准备多行选择模式", 鼠标按在第一行行首
    QMouseEvent pressEvent(QEvent::MouseButtonPress, firstPos, Qt::LeftButton, Qt::LeftButton, Qt::AltModifier);
    mce.mousePressEvent(&pressEvent);
    QCOMPARE(mce.m_altDragActive, true);

    // 鼠标拖动到第3行
    QMouseEvent moveEvent(QEvent::MouseMove, pos3rd, Qt::NoButton, Qt::NoButton, Qt::AltModifier);
    mce.mouseMoveEvent(&moveEvent);
    QCOMPARE(mce.m_extraCursors.size(), 0);

    // 鼠标释放，进入"多行选择模式"
    QMouseEvent releaseEvent(QEvent::MouseButtonRelease, pos3rd, Qt::LeftButton, Qt::NoButton, Qt::AltModifier);
    mce.mouseReleaseEvent(&releaseEvent);
    QCOMPARE(mce.m_extraCursors.size(), 2);

    // 按下字母'X', 预期前3行都插入了X
    QKeyEvent xInsertEvent(QEvent::KeyPress, Qt::Key_X, Qt::NoModifier, "X");
    mce.keyPressEvent(&xInsertEvent);
    QCOMPARE(mce.toPlainText(), "X0123456789f();\n"
                                "X987654321g();\n"
                                "X000111222h();\n");

    // 按下Backspace, 预期前3行首个位置的X被删除, 内容恢复到初始
    QKeyEvent backSpaceEvent(QEvent::KeyPress, Qt::Key_Backspace, Qt::NoModifier);
    mce.keyPressEvent(&backSpaceEvent);
    QCOMPARE(mce.toPlainText(), "0123456789f();\n"
                                "987654321g();\n"
                                "000111222h();\n");

    // 按下Key_Delete, 预期前3行首个位置的0, 9分别被删除
    QKeyEvent deleteEvent(QEvent::KeyPress, Qt::Key_Delete, Qt::NoModifier);
    mce.keyPressEvent(&deleteEvent);
    QCOMPARE(mce.toPlainText(), "123456789f();\n"
                                "87654321g();\n"
                                "00111222h();\n");

    // 按下End， 光标移动到末尾, 插入字符X
    QKeyEvent endKeyEvent(QEvent::KeyPress, Qt::Key_End, Qt::NoModifier);
    mce.keyPressEvent(&endKeyEvent);
    mce.keyPressEvent(&xInsertEvent);
    QCOMPARE(mce.toPlainText(), "123456789f();X\n"
                                "87654321g();X\n"
                                "00111222h();X\n");

    // 连续按下三次方向键， 进入括号内
    QKeyEvent leftKeyEvent(QEvent::KeyPress, Qt::Key_Left, Qt::NoModifier);
    mce.keyPressEvent(&leftKeyEvent);
    mce.keyPressEvent(&leftKeyEvent);
    mce.keyPressEvent(&leftKeyEvent);

    // 括号内插入两个X
    mce.keyPressEvent(&xInsertEvent);
    mce.keyPressEvent(&xInsertEvent);
    QCOMPARE(mce.toPlainText(), "123456789f(XX);X\n"
                                "87654321g(XX);X\n"
                                "00111222h(XX);X\n");

    // 按下Home， 光标移动到行首, 删除8个字符
    static_assert(sizeof("00111222") - 1 == 8, "There must be 8 chars before h(XX);X\n");
    QKeyEvent homeKeyEvent(QEvent::KeyPress, Qt::Key_Home, Qt::NoModifier);
    mce.keyPressEvent(&homeKeyEvent);
    mce.keyPressEvent(&deleteEvent);
    mce.keyPressEvent(&deleteEvent);
    mce.keyPressEvent(&deleteEvent);
    mce.keyPressEvent(&deleteEvent);
    mce.keyPressEvent(&deleteEvent);
    mce.keyPressEvent(&deleteEvent);
    mce.keyPressEvent(&deleteEvent);
    mce.keyPressEvent(&deleteEvent);
    QCOMPARE(mce.toPlainText(), "9f(XX);X\n"
                                "g(XX);X\n"
                                "h(XX);X\n");

    // ctrl+z撤销批量操作， 撤销不会退出多行模式
    QKeyEvent undoEvent(QEvent::KeyPress, Qt::Key_Z, Qt::ControlModifier);
    mce.keyPressEvent(&undoEvent);
    QCOMPARE(mce.toPlainText(), "89f(XX);X\n"
                                "1g(XX);X\n"
                                "2h(XX);X\n");
    QCOMPARE(mce.m_extraCursors.isEmpty(), false);

    // ctrl+y重做不会退出多行模式
    QKeyEvent redoEvent(QEvent::KeyPress, Qt::Key_Y, Qt::ControlModifier);
    mce.keyPressEvent(&redoEvent);
    QCOMPARE(mce.toPlainText(), "9f(XX);X\n"
                                "g(XX);X\n"
                                "h(XX);X\n");
    QCOMPARE(mce.m_extraCursors.isEmpty(), false);

    // 按下Escape, 清理了多行光标， 事件在子类内显式接受， 不再冒泡给上一层
    QKeyEvent escapeEvent(QEvent::KeyPress, Qt::Key_Escape, Qt::NoModifier);
    escapeEvent.setAccepted(false);
    mce.keyPressEvent(&escapeEvent);
    QCOMPARE(escapeEvent.isAccepted(), true);
  }

  // 方向键, 粘贴(ctrl+v不会丢失多行选中状态) 行为预期正确
  void direction_paste_action_ok() {
    const QString plainText{"111\n"
                            "2222\n"
                            "2222"};
    MultiCursorEditor mce;

    mce.setPlainText(plainText);
    QString initialText = mce.toPlainText();
    QCOMPARE(initialText, plainText);
    QCOMPARE(mce.textCursor().position(), 0);

    // 获取第1行和第2行行首的坐标
    QTextCursor cursor = mce.textCursor();
    cursor.movePosition(QTextCursor::Start);
    QRect firstLineRect = mce.cursorRect(cursor);
    QPoint firstPos = firstLineRect.center();

    cursor.movePosition(QTextCursor::Down);
    cursor.movePosition(QTextCursor::StartOfLine);
    QRect line2ndRect = mce.cursorRect(cursor);
    QPoint pos2rd = line2ndRect.center();

    QKeyEvent altEvent(QEvent::KeyPress, Qt::Key_Alt, Qt::NoModifier);

    // 鼠标左键按在(0,0), 按下Alt, 鼠标左键按在(1,0), 按下Alt, 预期同时选中了前2行首列（额外光标数=1）
    // 鼠标左键点击(0,0), 按下Alt, 获取首个锚点
    {
      QMouseEvent press00Event(QEvent::MouseButtonPress, firstPos, Qt::LeftButton, Qt::LeftButton, Qt::NoModifier);
      mce.mousePressEvent(&press00Event);
      QCOMPARE(mce.m_altAnchorLine, -1);
      QCOMPARE(mce.m_altAnchorColumn, -1);
      mce.keyPressEvent(&altEvent);
      QCOMPARE(mce.m_altAnchorLine, 0);
      QCOMPARE(mce.m_altAnchorColumn, 0);
    }

    // 鼠标左键点击(1,0), 按下Alt, 获取末尾锚点, 多行选中成功
    {
      QMouseEvent press10Event(QEvent::MouseButtonPress, pos2rd, Qt::LeftButton, Qt::LeftButton, Qt::NoModifier);
      mce.mousePressEvent(&press10Event);
      mce.keyPressEvent(&altEvent);
      QCOMPARE(mce.m_extraCursors.size(), 1);
    }

    QCOMPARE(mce.toPlainText(), "111\n"
                                "2222\n"
                                "2222");
    checkPositionInBlock(mce, 0, {0});

    QKeyEvent undoEvent(QEvent::KeyPress, Qt::Key_Z, Qt::ControlModifier);

    QKeyEvent leftKeyEvent(QEvent::KeyPress, Qt::Key_Left, Qt::NoModifier);
    QKeyEvent rightKeyEvent(QEvent::KeyPress, Qt::Key_Right, Qt::NoModifier);
    QKeyEvent upKeyEvent(QEvent::KeyPress, Qt::Key_Up, Qt::NoModifier);
    QKeyEvent downKeyEvent(QEvent::KeyPress, Qt::Key_Down, Qt::NoModifier);

    QKeyEvent pasteShortCutEvent{QEvent::KeyPress, Qt::Key_V, Qt::ControlModifier};

    // 连续按下4次右键， 前两行都进入末尾， 但不会到下一行
    {
      // |111         111|
      // |2222        2222|
      // 2222         2222
      static_assert(sizeof("2222") - 1 == 4, "There must be 4 chars in 2222");

      checkPositionInBlock(mce, 0, {0});
      mce.keyPressEvent(&rightKeyEvent);
      mce.keyPressEvent(&rightKeyEvent);
      mce.keyPressEvent(&rightKeyEvent);
      mce.keyPressEvent(&rightKeyEvent);
      checkPositionInBlock(mce, 3, {4});

      mce.pasteAtCursors("X");
      QCOMPARE(mce.toPlainText(), "111X\n"
                                  "2222X\n"
                                  "2222");
      checkPositionInBlock(mce, 4, {5});

      mce.keyPressEvent(&undoEvent);
      checkPositionInBlock(mce, 3, {4});
      QCOMPARE(mce.toPlainText(), "111\n"
                                  "2222\n"
                                  "2222");
      QCOMPARE(mce.m_extraCursors.size(), 1);
    }

    // 连续按下2次下方向键, 到下边界了； 按下1次右方向键， 再按下2次上方向键, 到上边界了
    {
      checkPositionInBlock(mce, 3, {4});
      mce.keyPressEvent(&downKeyEvent);
      mce.keyPressEvent(&downKeyEvent);
      checkPositionInBlock(mce, 3, {4});

      // 111|         111           111          111|
      // 2222|        222|2         2222|        2222|
      // 2222         2222|         2222|        2222
      mce.pasteAtCursors("X");
      QCOMPARE(mce.toPlainText(), "111\n"
                                  "222X2\n"
                                  "2222X");
      checkPositionInBlock(mce, 4, {5});
      mce.keyPressEvent(&undoEvent);
      checkPositionInBlock(mce, 3, {4});
      QCOMPARE(mce.toPlainText(), "111\n"
                                  "2222\n"
                                  "2222");
      QCOMPARE(mce.m_extraCursors.size(), 1);

      mce.keyPressEvent(&rightKeyEvent);
      checkPositionInBlock(mce, 4, {4});
      mce.keyPressEvent(&upKeyEvent);
      mce.keyPressEvent(&upKeyEvent);
      checkPositionInBlock(mce, 3, {4});

      mce.pasteAtCursors("XX\nYYY"); // 插入多行, 回退时光标位置正确
      QCOMPARE(mce.toPlainText(), "111XX\n"
                                  "2222YYY\n"
                                  "2222");
      checkPositionInBlock(mce, 5, {7});
      mce.keyPressEvent(&undoEvent);
      checkPositionInBlock(mce, 3, {4});
      QCOMPARE(mce.toPlainText(), "111\n"
                                  "2222\n"
                                  "2222");
      QCOMPARE(mce.m_extraCursors.size(), 1);
    }

    // 下面的行为依赖系统剪切板， 测试预期在此行之前增加
    {
      // control+v不会导致丢失多行选中
      mce.keyPressEvent(&pasteShortCutEvent);
      QCOMPARE(pasteShortCutEvent.isAccepted(), true);
      QCOMPARE(mce.m_extraCursors.size(), 1);
    }
  }
};

#include "MultiCursorEditorTest.moc"
REGISTER_TEST(MultiCursorEditorTest, false)
