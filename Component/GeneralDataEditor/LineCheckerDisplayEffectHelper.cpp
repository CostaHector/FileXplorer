#include "LineCheckerDisplayEffectHelper.h"
#include "ColorTools.h"
#include <QTextBlock>
#include <QLineEdit>
#include <QPainter>
#include <QStyleOptionViewItem>
#include <QSet>
#include <QString>

namespace LineCheckerDisplayEffectHelper{
QColor badLineBackground() { return QColor(255, 220, 220); }
QColor badLineForeground() { return Qt::darkRed; }
bool isCastLineAllowed(const QSet<QString> &checker, const QString &line) {
  return checker.contains(line.toLower()); // 全小写
}
bool isStudioLineAllowed(const QSet<QString> &checker, const QString &line) {
  return checker.contains(line); // 大小写敏感
}
// return true: if paint finished. no need call base class
// return false: if still need call base class
bool paintPlainTextEditWithChecker(QPainter& painter, QStyleOptionViewItem&& opt, const QString& textLF, const QSet<QString>& lineChecker) {
  // 1) 让 QStyle 画背景/选中/hover，但不画文本
  opt.text.clear();                          // 阻止 drawControl 画文本
  if (opt.widget != nullptr) {
    opt.widget->style()->drawControl(QStyle::CE_ItemViewItem, &opt, &painter, opt.widget);
  }
  if (textLF.isEmpty()) {
    return false;
  }
  if (lineChecker.isEmpty()) {
    return false;
  }

  // 2) 逐行画文本，不满足 checker 的行特殊着色
  const QStringList lines = textLF.split('\n', Qt::KeepEmptyParts);

  QFontMetrics fm(opt.font);
  const int lineH   = fm.height();
  const int left    = opt.rect.left() + 4;
  const int width   = opt.rect.width() - 8;
  int y             = opt.rect.top();

  const bool selected = opt.state & QStyle::State_Selected;
  const QColor normalColor = selected
                                 ? opt.palette.color(QPalette::HighlightedText)
                                 : opt.palette.color(QPalette::Text);

  for (const QString &line : lines) {
    const bool ok = isCastLineAllowed(lineChecker, line);
    QRect lineRect(left, y, width, lineH);
    if (!ok) {
      if (!selected) {
        painter.fillRect(lineRect, badLineBackground());
      }
      painter.setPen(badLineForeground());
      QFont f = opt.font;
      f.setItalic(true);
      painter.setFont(f);
    } else {
      painter.setPen(normalColor);
      painter.setFont(opt.font);
    }

    const QString draw = fm.elidedText(line, Qt::ElideRight, width);
    painter.drawText(lineRect, Qt::AlignLeft | Qt::AlignVCenter, draw);
    y += lineH;
  }

  // 3) 角标
  QRect badge = opt.rect;
  badge.setSize(QSize(20, 20));
  painter.fillRect(badge, ColorTools::GRAY_AND_HALF_TRANS);
  painter.setPen(Qt::white);
  painter.setFont(opt.font);
  painter.drawText(badge, Qt::AlignCenter, QString::number(lines.size()));
  return true;
}

QList<QTextEdit::ExtraSelection> updateHighlightsCore(QTextBlock block, const QSet<QString>& lineChecker) {
  QList<QTextEdit::ExtraSelection> selections;
  while (block.isValid()) {
    if (!isCastLineAllowed(lineChecker, block.text())) {
      QTextEdit::ExtraSelection sel;
      sel.format.setBackground(badLineBackground());
      sel.format.setProperty(QTextFormat::FullWidthSelection, true);
      sel.format.setForeground(badLineForeground());
      sel.format.setFontItalic(true);
      // sel.format.setUnderlineColor(badLineForeground());
      // sel.format.setUnderlineStyle(QTextCharFormat::DashUnderline);

      // 空选区，停在行首 —— FullWidthSelection 才能铺满整行
      sel.cursor = QTextCursor(block);
      // 不要再 movePosition(EndOfBlock, KeepAnchor)

      selections.append(sel);
    }
    block = block.next();
  }
  return selections;
}

// 展示态（delegate paint 用）
// return true:  已绘制完毕，不需要再调基类 paint
// return false: 仍需调基类 paint
bool paintLineEditWithChecker(QPainter& painter, QStyleOptionViewItem&& opt, const QString& text, const QSet<QString>& lineChecker) {
  // 1) 让 style 画背景/选中/hover，但不画文本
  opt.text.clear();
  if (opt.widget != nullptr) {
    opt.widget->style()->drawControl(QStyle::CE_ItemViewItem, &opt, &painter, opt.widget);
  }
  if (text.isEmpty() || lineChecker.isEmpty()) {
    return false;
  }

  // 2) 单行判断
  const bool ok = isStudioLineAllowed(lineChecker, text);
  const bool selected = opt.state & QStyle::State_Selected;

  QRect textRect = opt.rect.adjusted(4, 0, -4, 0);

  if (!ok && !selected) {
    painter.fillRect(textRect, badLineBackground());
  }
  if (!ok) {
    painter.setPen(badLineForeground());
    QFont f = opt.font;
    f.setItalic(true);
    painter.setFont(f);
  } else {
    const QColor normalColor = selected
                                   ? opt.palette.color(QPalette::HighlightedText)
                                   : opt.palette.color(QPalette::Text);
    painter.setPen(normalColor);
    painter.setFont(opt.font);
  }

  QFontMetrics fm(opt.font);
  const QString draw = fm.elidedText(text, Qt::ElideRight, textRect.width());
  painter.drawText(textRect, Qt::AlignLeft | Qt::AlignVCenter, draw);
  return true;
}

// 编辑态：由 LineEditChecker::paintEvent 调用
// 基类已经画完文本/光标/选中/边框，这里只叠一层半透明背景
void paintLineEditInEditor(QLineEdit* edit, QPainter& painter, const QSet<QString>& lineChecker) {
  if (edit == nullptr || lineChecker.isEmpty()) return;
  if (isStudioLineAllowed(lineChecker, edit->text())) return;

  // Multiply：白色底乘粉色→粉色底；黑色文字乘粉色→仍黑，文字完整保留
  painter.setCompositionMode(QPainter::CompositionMode_Multiply);
  painter.fillRect(edit->contentsRect(), badLineBackground());
}

}
