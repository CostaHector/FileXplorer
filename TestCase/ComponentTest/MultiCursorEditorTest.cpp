#include <QtTest/QtTest>
#include "PlainTestSuite.h"
#include "OnScopeExit.h"

#include <QSignalSpy>

#include "BeginToExposePrivateMember.h"
#include "MultiCursorEditor.h"
#include "EndToExposePrivateMember.h"

#include <QLabel>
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
  }

  // Alt+鼠标左键按住拖动触发, 多行选择模式基础功能
  void delete_backspace_insert_paste_direction_undo_redo_escape_ok() {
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

    // 按下Alt不放， 鼠标左键按在首行首列前不放, 垂直向下拖动到第3行, 预期同时选中了前两行（额外光标数=2）, 闪烁定时器活跃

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

    // 按下Home， 光标移动到行守, 删除8个字符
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

    // 连续按下8次方向键， 每一行都进入末尾， 但不会到下一行
    static_assert(sizeof("9f(XX);X") - 1 == 8, "There must be 8 chars in 9f(XX);X");
    QKeyEvent rightKeyEvent(QEvent::KeyPress, Qt::Key_Right, Qt::NoModifier);
    mce.keyPressEvent(&rightKeyEvent);
    mce.keyPressEvent(&rightKeyEvent);
    mce.keyPressEvent(&rightKeyEvent);
    mce.keyPressEvent(&rightKeyEvent);
    mce.keyPressEvent(&rightKeyEvent);
    mce.keyPressEvent(&rightKeyEvent);
    mce.keyPressEvent(&rightKeyEvent);
    mce.keyPressEvent(&rightKeyEvent);

    // 按下删除键， 删掉了末尾的X， 不能删除\n
    QKeyEvent backspaceEvent(QEvent::KeyPress, Qt::Key_Backspace, Qt::NoModifier);
    mce.keyPressEvent(&backspaceEvent);
    QCOMPARE(mce.toPlainText(), "9f(XX);\n"
                                "g(XX);\n"
                                "h(XX);\n");
    QCOMPARE(mce.textCursor().position(), 7); // 最上面的光标位置为7

    // 剪切板内只有单行内容粘贴时， pasteAtCursors广播到所有选中行
    mce.pasteAtCursors("++i");
    QCOMPARE(mce.toPlainText(), "9f(XX);++i\n"
                                "g(XX);++i\n"
                                "h(XX);++i\n");
    // 剪切板内有多行内容粘贴时， pasteAtCursors要求行数和选中函数一致
    mce.pasteAtCursors(";\n;\n;");
    QCOMPARE(mce.toPlainText(), "9f(XX);++i;\n"
                                "g(XX);++i;\n"
                                "h(XX);++i;\n");

    // 按下Escape, 退出了多行模式, 清理了多行光标， 不冒泡给上一层
    QKeyEvent escapeEvent(QEvent::KeyPress, Qt::Key_Escape, Qt::NoModifier);
    mce.keyPressEvent(&escapeEvent);
    QCOMPARE(escapeEvent.isAccepted(), true);
    QCOMPARE(mce.m_extraCursors.isEmpty(), true);

    // ctrl+z撤销批量操作， 撤销会退出多行模式
    QKeyEvent undoEvent(QEvent::KeyPress, Qt::Key_Z, Qt::ControlModifier);
    mce.keyPressEvent(&undoEvent);
    QCOMPARE(mce.toPlainText(), "9f(XX);++i\n"
                                "g(XX);++i\n"
                                "h(XX);++i\n");
    QCOMPARE(mce.m_extraCursors.isEmpty(), true);

    // ctrl+y重做批量操作
    QKeyEvent redoEvent(QEvent::KeyPress, Qt::Key_Y, Qt::ControlModifier);
    mce.keyPressEvent(&redoEvent);
    QCOMPARE(mce.toPlainText(), "9f(XX);++i;\n"
                                "g(XX);++i;\n"
                                "h(XX);++i;\n");
    QCOMPARE(mce.m_extraCursors.isEmpty(), true);

    // 按下Escape, 没有要清理的多行光标， 冒泡给上一层
    escapeEvent.setAccepted(false);
    mce.keyPressEvent(&escapeEvent);
    QCOMPARE(escapeEvent.isAccepted(), false);
  }
};

#include "MultiCursorEditorTest.moc"
REGISTER_TEST(MultiCursorEditorTest, false)
