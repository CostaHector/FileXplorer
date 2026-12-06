#ifndef MULTICURSOREDITOR_H
#define MULTICURSOREDITOR_H
#include <QPlainTextEdit>
#include <QPoint>
#include <QTextCursor>

/* 简易文本编辑器++
需求背景: 在重命名批量文件时, 会将文件名按行显示在QPlainTextEdit, 用户期望在编辑文件名时, 能够使用多行功能:
1. 类似notpad++中的Alt多选功能, 这里按照如下方式实现:
1.1 第一种触发方式: 为用户先后两次按下alt键时, 将首/尾两次按下时的行列点作为多行单列光标来源, 列号取决于尾次的列(不要考虑前后两次跨列的情况); 完成一轮选择后清空Alt点选中信息;
1.2 第二种触发方式: 按下Alt不放, 鼠标左键按下并拖拽一段距离后释放, 用起点/终点的行列作为多行光标来源
   (列号取终点所在列); 拖动距离未达阈值时视为普通点击.
2. 可见ASCII字符允许在选中的多行光变处通过键盘输入直接插入;
3. 若当前系统剪切板中有一行文本, 则ctrl+v粘贴时, 把这一行文本插入到每一行的光标处, 每一行的光标都移动到插入后的位置;
   若当前系统剪切板中有选中行数文本, 则ctrl+v粘贴时, 按顺序将剪切版中的文本插入到对应行光标处, 每一行的光标都移动到插入后的位置;
   行数不匹配时, 忽略粘贴行为;
4. qtcreater的多行选中后按下Home键将多行的光标移动到首列, 按下Home键将多行的光标移动各行的尾列
5. backspace/delete按键将 各自删除多行光标的前一个字符/后一个字符
6. ctrl+z时撤销多行操作, ctrl+y时重做多行操作
7. Escape清空Alt锚点和多行光标
8. 提示交互GUI
9. 有多行选中时:
9.1 支持左右方向键让多行选中光标同时左移1、右移1， 若已经到了本行边界，则本行光标保持不动，其他行光标继续移动;
9.2 支持上下方向键让多行光标同时上移/下移一行, 最上/最下方光标到边界后, 忽略本次操作, 若哪一行字符长度不够原本的光标长度, 直接使用末尾位置, 且不再恢复原位置
*/

class QLabel;
class QTimer;
class MultiCursorEditor : public QPlainTextEdit {
public:
  explicit MultiCursorEditor(QWidget *parent = nullptr);

protected:
  // 点击一点, 按下Alt; 点击另一点, 按下Alt
  // Alt 第一次按下时: 行列有效则立刻记录当前光标行列;
  // Alt 第二次按下时: 立刻用首/尾两次的行列判断是否需要生成多行光标(行数 <= 1 则不生成),
  // 无论是否生成, 都视为完成一轮选择并清空 Alt 锚点信息.
  void keyPressEvent(QKeyEvent *event) override;

  // 鼠标点击只结束多光标编辑, 不清空 Alt 锚点:
  void mousePressEvent(QMouseEvent *event) override;

  // Alt + 鼠标左键拖拽: 按下时记录起点, 拖动超过阈值后接管, 释放时用起点/终点构建多行光标.
  void mouseMoveEvent(QMouseEvent *event) override;
  void mouseReleaseEvent(QMouseEvent *event) override;

  void insertFromMimeData(const QMimeData *source) override;

  void paintEvent(QPaintEvent *event) override;

private:
  void handleAltPressed();

  // 两种触发方式(两次 Alt / Alt 拖拽)共用的核心: 按行范围 + 列号生成多行光标.
  // hintLine/hintColumn 仅用于提示文案.
  // 成功生成返回 true; 行数不足或光标无效时清理多光标并返回 false.
  bool applyMultiLineCursors(int firstLine, int lastLine, int column, int hintLine, int hintColumn);

  // 返回按文档位置排序并去重后的全部光标(主光标 + 额外光标).
  QList<QTextCursor> allCursors() const {
    QList<QTextCursor> cursors;
    cursors.reserve(m_extraCursors.size() + 1);
    cursors.append(textCursor());
    cursors.append(m_extraCursors);

    std::sort(cursors.begin(), cursors.end(),
              [](const QTextCursor &lhs, const QTextCursor &rhs) {
                return lhs.position() < rhs.position();
              });

    QList<QTextCursor> result;
    result.reserve(cursors.size());
    for (const QTextCursor &cursor : cursors) {
      if (result.isEmpty() || result.last().position() != cursor.position())
        result.append(cursor);
    }
    return result;
  }

  // 在同一个 edit block 中修改所有光标, 因此一次 Ctrl+Z 就能撤销整次多行操作.
  // template <typename Function>
  using Function = std::function<void(QTextCursor &cursor, int)>;
  void editAllCursors(Function function);

  static QList<QTextCursor> normalizeCursors(QList<QTextCursor> cursors);

  void insertTextAtCursors(const QString &text);

  void pasteAtCursors(const QString &clipboardText);

  void backspaceAtCursors();

  void deleteAtCursors();

  void moveCursorsToLineBoundary(bool toEnd);

  // 左右方向键: 所有光标同时左移/右移一列.
  // 已在本行边界(首列/尾列)的光标保持不动, 其余行继续移动.
  void moveCursorsHorizontally(bool toRight);
  // 上下方向键: 多行光标同时上移/下移一行, 最上/最下方光标到边界后, 忽略本次操作
  // 若哪一行字符长度不够原本的光标长度, 直接使用末尾位置, 且不再恢复原位置
  bool moveCursorsVertically(bool toDown);

  bool clearExtraCursors();

  bool hasAltAnchor() const { return m_altAnchorLine >= 0; }

  void clearAltAnchor() {
    m_altAnchorLine = -1;
    m_altAnchorColumn = -1;
  }

  // 显示一条交互提示: 位置在当前光标所在行列的下方几个像素, X 秒后自动隐藏.
  void showHint(const QString &text);

  QList<QTextCursor> m_extraCursors;
  // 第一次 Alt 记录下来的行列; 行号为 -1 表示当前没有待完成的 Alt 锚点.
  int m_altAnchorLine = -1;
  int m_altAnchorColumn = -1;

  // Alt + 左键拖拽生成多光标的状态; 坐标为 viewport 坐标系.
  bool m_altDragActive = false;
  QPoint m_altDragStartPos;

  QLabel *m_hintLabel = nullptr;
  QTimer *m_hintTimer = nullptr;
};

#endif // MULTICURSOREDITOR_H
