#include "MultiCursorEditor.h"
#include <QApplication>
#include <QLabel>
#include <QTimer>
#include <QMouseEvent>
#include <QPaintEvent>
#include <QPainter>
#include <QTextBlock>
#include <QMimeData>

MultiCursorEditor::MultiCursorEditor(QWidget *parent) : QPlainTextEdit{parent} {
  // 交互提示标签; 不接收鼠标事件, 不阻塞编辑.
  // 每次显示时移动到当前光标所在行列的下方.
  m_hintLabel = new QLabel(viewport());
  m_hintLabel->setAttribute(Qt::WA_TransparentForMouseEvents);
  m_hintLabel->setStyleSheet(
      "QLabel {"
      "  background-color: rgba(255, 250, 180, 220);"
      "  border: 1px solid #b0a000;"
      "  padding: 2px 4px;"
      "}");
  m_hintLabel->move(0, 0);
  m_hintLabel->hide();

  // 每条提示只显示 X 秒, 之后自动隐藏.
  m_hintTimer = new QTimer(this);
  m_hintTimer->setSingleShot(true);
  m_hintTimer->setInterval(3000);
  connect(m_hintTimer, &QTimer::timeout, this, [this] {
    m_hintLabel->hide();
  });

  setWindowTitle("Simple Notepad++");
}

void MultiCursorEditor::mousePressEvent(QMouseEvent *event) {
  // Alt + 鼠标左键: 进入 "拖拽生成多光标" 模式, 只记录起点, 等释放时再结算.
  // 这里不清空 Alt 锚点, 两次 Alt 的老路径仍然可用.
  if (event->button() == Qt::LeftButton && event->modifiers().testFlag(Qt::AltModifier)) {
    clearExtraCursors();
    m_altDragActive = true;
    m_altDragStartPos = event->pos();
    QPlainTextEdit::mousePressEvent(event);
    return;
  }

  m_altDragActive = false;
  // 鼠标点击只结束多光标编辑, 不清空 Alt 锚点:
  // 用户可能是: 第一次 Alt -> 鼠标点击到目标行 -> 第二次 Alt.
  clearExtraCursors();
  QPlainTextEdit::mousePressEvent(event);
}

void MultiCursorEditor::mouseMoveEvent(QMouseEvent *event) {
  if (m_altDragActive && (event->buttons() & Qt::LeftButton)) {
    // 未超过拖拽阈值前不接管, 保证 "Alt 轻点一下" 仍然等价于普通点击.
    if ((event->pos() - m_altDragStartPos).manhattanLength() >= QApplication::startDragDistance()) {
      // 拖拽阶段不转给基类, 避免同时产生一个普通文本选区.
      event->accept();
      return;
    }
  }

  QPlainTextEdit::mouseMoveEvent(event);
}

void MultiCursorEditor::mouseReleaseEvent(QMouseEvent *event) {
  if (!m_altDragActive || event->button() != Qt::LeftButton) {
    QPlainTextEdit::mouseReleaseEvent(event);
    return;
  }

  m_altDragActive = false;

  const QPoint releasePos = event->pos();
  const bool isDragged{(releasePos - m_altDragStartPos).manhattanLength() >= QApplication::startDragDistance()};

  // 本轮拖拽到此结束, 丢弃可能残留的 Alt 锚点.
  clearAltAnchor();

  if (!isDragged) {
    // 没拖动: 等同一次普通点击, 什么都不做.
    clearExtraCursors();
    QPlainTextEdit::mouseReleaseEvent(event);
    return;
  }

  // 起点和终点各自换算成文档光标, 行列都取有效文本块.
  const QTextCursor fromCursor = cursorForPosition(m_altDragStartPos);
  const QTextCursor toCursor = cursorForPosition(releasePos);
  if (!fromCursor.block().isValid() || !toCursor.block().isValid()) {
    clearExtraCursors();
    QPlainTextEdit::mouseReleaseEvent(event);
    return;
  }

  const int fromLine = fromCursor.blockNumber();
  const int toLine = toCursor.blockNumber();
  const int firstLine = qMin(fromLine, toLine);
  const int lastLine = qMax(fromLine, toLine);
  // 列号取决于终点(尾次)的列, 与两次 Alt 的规则保持一致.
  const int column = toCursor.positionInBlock();

  applyMultiLineCursors(firstLine, lastLine, column, toLine, column);
  QPlainTextEdit::mouseReleaseEvent(event);
}

void MultiCursorEditor::insertFromMimeData(const QMimeData *source) {
  if (m_extraCursors.isEmpty()) {
    QPlainTextEdit::insertFromMimeData(source);
    return;
  }

  pasteAtCursors(source->text());
}

void MultiCursorEditor::keyPressEvent(QKeyEvent *event) {
  const int ky = event->key();
  if (ky == Qt::Key_Alt && !event->isAutoRepeat()) {
    handleAltPressed();
    event->accept();
    return;
  }

  // Esc: 清空所有光标, 同时丢弃上一次的 Alt 锚点.
  // 即使当前没有多光标也要清锚点, 所以放在下面的空判断之前.
  // 当存在光标被清理时, 接受并直接返回;
  // 没有光标被清理时, 交给基类, 以便 Esc 能继续冒泡(比如关闭对话框).
  if (ky == Qt::Key_Escape) {
    bool isCleared = clearExtraCursors();
    clearAltAnchor();
    showHint(QStringLiteral("cleared"));
    if (isCleared) {
      event->setAccepted(true);
      return;
    }
    QPlainTextEdit::keyPressEvent(event);
    return;
  }

  if (m_extraCursors.isEmpty()) {
    QPlainTextEdit::keyPressEvent(event);
    return;
  }

  const Qt::KeyboardModifiers modifiers = event->modifiers();
  const bool hasControl = modifiers.testFlag(Qt::ControlModifier);
  const bool hasAlt = modifiers.testFlag(Qt::AltModifier);
  const bool hasMeta = modifiers.testFlag(Qt::MetaModifier);

  // Ctrl+Z / Ctrl+Y (或 Ctrl+Shift+Z) 直接交给 QPlainTextEdit.
  // 多行编辑是在同一个 edit block 中完成的, 所以这里会一次性撤销/重做.
  if (event->matches(QKeySequence::Undo)) {
    if (document()->isUndoAvailable()) {
      document()->undo();
      QList<QTextCursor> all = allCursors();
      QList<QTextCursor> fixed = normalizeCursors(all);
      if (!fixed.isEmpty()) {
        setTextCursor(fixed.first());
        m_extraCursors = fixed.mid(1);
        viewport()->update();
      }
    }
    event->accept();
    return;
  } else if (event->matches(QKeySequence::Redo)) {
    if (document()->isRedoAvailable()) {
      document()->redo();
      QList<QTextCursor> all = allCursors();
      QList<QTextCursor> fixed = normalizeCursors(all);
      if (!fixed.isEmpty()) {
        setTextCursor(fixed.first());
        m_extraCursors = fixed.mid(1);
        viewport()->update();
      }
    }
    event->accept();
    return;
  }

  // 粘贴由 insertFromMimeData() 统一处理, 这样右键菜单粘贴也能保持多光标行为.
  if (event->matches(QKeySequence::Paste)) {
    paste();
    event->accept();
    return;
  }

  if (ky == Qt::Key_Backspace && !hasControl && !hasAlt && !hasMeta) {
    backspaceAtCursors();
    event->accept();
    return;
  }

  if (ky == Qt::Key_Delete && !hasControl && !hasAlt && !hasMeta) {
    deleteAtCursors();
    event->accept();
    return;
  }

  if (ky == Qt::Key_Home && !hasControl && !hasAlt && !hasMeta) {
    moveCursorsToLineBoundary(false);
    event->accept();
    return;
  }

  if (ky == Qt::Key_End && !hasControl && !hasAlt && !hasMeta) {
    moveCursorsToLineBoundary(true);
    event->accept();
    return;
  }

  // 左右方向键: 多行光标同时左移/右移一列, 到边界的那一行保持不动.
  if ((ky == Qt::Key_Left || ky == Qt::Key_Right) && !hasControl && !hasAlt && !hasMeta) {
    moveCursorsHorizontally(ky == Qt::Key_Right);
    event->accept();
    return;
  }
  // 上下方向键: 多行光标同时上移/下移一行, 最上/最下方光标到边界后, 忽略本次操作
  // 若哪一行字符长度不够原本的光标长度, 直接使用末尾位置, 且不再恢复原位置
  if ((ky == Qt::Key_Up || ky == Qt::Key_Down) && !hasControl && !hasAlt && !hasMeta) {
    moveCursorsVertically(ky == Qt::Key_Down);
    event->accept();
    return;
  }

  // 只处理可见 ASCII 字符. 其他按键保留原有行为, 同时结束本次多光标编辑.
  const QString text = event->text();
  bool visibleAscii = !text.isEmpty() && !hasControl && !hasAlt && !hasMeta;
  for (const QChar ch : text) {
    const ushort code = ch.unicode();
    if (code < 0x20 || code > 0x7e) {
      visibleAscii = false;
      break;
    }
  }

  if (visibleAscii) {
    insertTextAtCursors(text);
    event->accept();
    return;
  }

  QPlainTextEdit::keyPressEvent(event);
}

void MultiCursorEditor::paintEvent(QPaintEvent *event) {
  QPlainTextEdit::paintEvent(event);

  if (m_extraCursors.isEmpty() || !hasFocus()) {
    return;
  }

  QPainter painter(viewport());
  QPen pen(palette().color(QPalette::Text));
  pen.setWidth(1);
  painter.setPen(pen);

  // 主光标由 QPlainTextEdit 自己绘制, 这里只绘制额外光标.
  for (const QTextCursor &cursor : m_extraCursors) {
    const QRect rect = cursorRect(cursor);
    painter.drawLine(rect.left(), rect.top(), rect.left(), rect.bottom());
  }
}

void MultiCursorEditor::handleAltPressed() {
  const QTextCursor cursor = textCursor();
  const QTextBlock block = cursor.block();

  // 行列有效: 光标必须落在文档中一个有效的文本块上.
  if (!block.isValid()) {
    clearAltAnchor();
    return;
  }

  const int line = block.blockNumber();
  const int column = cursor.positionInBlock();

  // 第一次 Alt: 行列有效时立刻记录当前光标的行列, 并结束之前可能存在的多光标.
  if (!hasAltAnchor()) {
    clearExtraCursors();
    m_altAnchorLine = line;
    m_altAnchorColumn = column;
    showHint(QStringLiteral("1 （%1,%2）").arg(line).arg(column));
    return;
  }

  // 第二次 Alt: 首/尾两次按下时的行构成范围, 列号取决于尾次(本次)的列.
  // 若文档在这期间变化过, 锚点可能已失效: 此时以当前位置重新开始, 提示 start.
  if (m_altAnchorLine >= document()->blockCount() || !document()->findBlockByNumber(m_altAnchorLine).isValid()) {
    m_altAnchorLine = line;
    m_altAnchorColumn = column;
    showHint(QStringLiteral("1'（%1,%2）").arg(line).arg(column));
    return;
  }

  const int firstLine = qMin(m_altAnchorLine, line);
  const int lastLine = qMax(m_altAnchorLine, line);

  // 本轮选择到此结束, 无论最终是否生成多光标都清空 Alt 锚点信息.
  clearAltAnchor();

  applyMultiLineCursors(firstLine, lastLine, column, line, column);
}

bool MultiCursorEditor::applyMultiLineCursors(int firstLine, int lastLine, int column, int hintLine, int hintColumn) {
  // 行数 <= 1 时无需创建多行光标, 同时清掉可能残留的旧多光标.
  const int linesCnt{lastLine - firstLine + 1};
  if (linesCnt <= 1) {
    clearExtraCursors();
    showHint(QStringLiteral("noneed"));
    return false;
  }

  QList<QTextCursor> cursors;
  QTextBlock currentBlock = document()->findBlockByNumber(firstLine);
  for (int currentLine = firstLine; currentLine <= lastLine && currentBlock.isValid(); ++currentLine) {
    // block.length() 包含行尾的换行符, 光标最远只能到 length()-1.
    const int maxColumn = qMax(0, currentBlock.length() - 1);
    const int targetColumn = qMin(column, maxColumn);

    QTextCursor lineCursor(currentBlock);
    lineCursor.setPosition(currentBlock.position() + targetColumn);
    cursors.append(lineCursor);

    currentBlock = currentBlock.next();
  }

  if (cursors.isEmpty()) {
    showHint(QStringLiteral("noneed"));
    return false;
  }

  // 第一行使用控件本身的光标, 其余行作为额外光标保存并绘制.
  setTextCursor(cursors.first());
  m_extraCursors = cursors.mid(1);
  viewport()->update();

  showHint(QStringLiteral("2 （%1,%2） %3 lines").arg(hintLine).arg(hintColumn).arg(linesCnt));
  return true;
}

void MultiCursorEditor::editAllCursors(Function function) {
  QList<QTextCursor> cursors = allCursors();
  if (cursors.isEmpty())
    return;

  QTextCursor editBlockCursor(document());
  editBlockCursor.beginEditBlock();
  for (int i = 0; i < cursors.size(); ++i) {
    function(cursors[i], i);
  }
  editBlockCursor.endEditBlock();

  // 删除/退格可能让两个光标落到同一位置, 需要重新排序去重.
  cursors = normalizeCursors(cursors);
  if (cursors.isEmpty())
    return;

  setTextCursor(cursors.first());
  m_extraCursors = cursors.mid(1);
  viewport()->update();
}

QList<QTextCursor> MultiCursorEditor::normalizeCursors(QList<QTextCursor> cursors) {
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

void MultiCursorEditor::insertTextAtCursors(const QString &text) {
  editAllCursors([&text](QTextCursor &cursor, int) {
    cursor.insertText(text);
  });
}

void MultiCursorEditor::pasteAtCursors(const QString &clipboardText) {
  QString text = clipboardText;
  if (text.isEmpty()) {
    return;
  }

  // 统一换行符, 并去掉文本末尾因换行产生的空行.
  text.replace(QStringLiteral("\r\n"), QStringLiteral("\n"));
  text.replace(QLatin1Char('\r'), QLatin1Char('\n'));

  QStringList lines = text.split(QLatin1Char('\n'));
  while (lines.size() > 1 && lines.last().isEmpty())
    lines.removeLast();

  if (lines.isEmpty())
    return;

  const int cursorCount = allCursors().size();
  if (lines.size() == 1) {
    // 单行文本粘贴到每一个光标处.
    const QString line = lines.first();
    editAllCursors([&line](QTextCursor &cursor, int) {
      cursor.insertText(line);
    });
  } else if (lines.size() == cursorCount) {
    // 行数与光标数一致时, 按行顺序粘贴到对应光标.
    editAllCursors([&lines](QTextCursor &cursor, int index) {
      cursor.insertText(lines.at(index));
    });
  }
  // 行数不匹配: 忽略本次粘贴.
}


void MultiCursorEditor::backspaceAtCursors() {
  editAllCursors([](QTextCursor &cursor, int) {
    if (cursor.hasSelection()) {
      cursor.removeSelectedText();
    } else if (cursor.movePosition(QTextCursor::PreviousCharacter,
                                   QTextCursor::KeepAnchor)) {
      cursor.removeSelectedText();
    }
  });
}

void MultiCursorEditor::deleteAtCursors() {
  editAllCursors([](QTextCursor &cursor, int) {
    if (cursor.hasSelection()) {
      cursor.removeSelectedText();
    } else if (cursor.movePosition(QTextCursor::NextCharacter,
                                   QTextCursor::KeepAnchor)) {
      cursor.removeSelectedText();
    }
  });
}

void MultiCursorEditor::moveCursorsToLineBoundary(bool toEnd) {
  editAllCursors([toEnd](QTextCursor &cursor, int) {
    cursor.movePosition(toEnd ? QTextCursor::EndOfBlock
                              : QTextCursor::StartOfBlock,
                        QTextCursor::MoveAnchor);
  });
}

void MultiCursorEditor::moveCursorsHorizontally(bool toRight) {
  QList<QTextCursor> cursors = allCursors();

  // 只是移动光标, 不修改文档, 所以不进 edit block, 也不产生撤销步骤.
  for (QTextCursor &cursor : cursors) {
    // 多行光标是单列光标; 若某个光标带选区, 先折叠到当前一端, 保持行为可预期.
    if (cursor.hasSelection())
      cursor.clearSelection();

    const QTextBlock block = cursor.block();
    if (!block.isValid())
      continue;

    const int currentColumn = cursor.positionInBlock();
    // block.length() 包含行尾的换行符, 光标最远只能到 length()-1.
    const int maxColumn = qMax(0, block.length() - 1);

    if (toRight) {
      if (currentColumn >= maxColumn)
        continue;  // 已在本行尾列: 本行不动, 其他行继续
      cursor.setPosition(cursor.position() + 1);
    } else {
      if (currentColumn <= 0)
        continue;  // 已在本行首列: 本行不动, 其他行继续
      cursor.setPosition(cursor.position() - 1);
    }
  }

  // 移动后重新排序去重, 保证主光标是最靠前的一个.
  cursors = normalizeCursors(cursors);
  if (cursors.isEmpty())
    return;

  setTextCursor(cursors.first());
  m_extraCursors = cursors.mid(1);
  viewport()->update();
}

bool MultiCursorEditor::moveCursorsVertically(bool toDown) {
  QList<QTextCursor> cursors = allCursors();
  if (cursors.size() < 2) { // 由默认行为控制
    return false;
  }

  QList<QTextCursor> sorted = normalizeCursors(cursors);
  const QTextCursor &topCursor = sorted.first();
  const QTextCursor &bottomCursor = sorted.last();

  if (toDown) {
    // 向下：最下方光标没有下一行 → 全部不动
    if (!bottomCursor.block().next().isValid()) {
      return false;
    }
  } else {
    // 向上：最上方光标没有上一行 → 全部不动
    if (!topCursor.block().previous().isValid()) {
      return false;
    }
  }

  for (auto &cursor : cursors) {
    if (cursor.hasSelection()) {
      cursor.clearSelection();
    }

    QTextBlock blk = cursor.block();
    QTextBlock targetBlk = toDown ? blk.next() : blk.previous();
    int wantCol = cursor.positionInBlock();
    int maxCol = targetBlk.length() - 1;
    int realCol = qMin(wantCol, maxCol);

    cursor.setPosition(targetBlk.position() + realCol);
  }

  cursors = normalizeCursors(cursors);
  setTextCursor(cursors.first());
  m_extraCursors = cursors.mid(1);
  viewport()->update();

  return true;
}

bool MultiCursorEditor::clearExtraCursors() {
  if (m_extraCursors.isEmpty()) {
    return false;
  }
  m_extraCursors.clear();
  viewport()->update();
  return true;
}

// 显示一条交互提示: 位置在当前光标所在行列的下方几个像素, X 秒后自动隐藏.
void MultiCursorEditor::showHint(const QString &text) {
  m_hintLabel->setText(text);
  m_hintLabel->adjustSize();

  // cursorRect() 返回主光标在视口中的矩形, 把提示放到它下面一点.
  const QRect cursorRectangle = cursorRect();
  const int maxX = qMax(0, viewport()->width() - m_hintLabel->width());
  const int maxY = qMax(0, viewport()->height() - m_hintLabel->height());
  const int hintX = qBound(0, cursorRectangle.left(), maxX);
  const int hintY = qBound(0, cursorRectangle.bottom() + 6, maxY);
  m_hintLabel->move(hintX, hintY);

  m_hintLabel->show();
  m_hintLabel->raise();
  m_hintTimer->start();
}