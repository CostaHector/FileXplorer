#ifndef LINECHECKERDISPLAYEFFECTHELPER_H
#define LINECHECKERDISPLAYEFFECTHELPER_H

class QPainter;
class QStyleOptionViewItem;
class QLineEdit;
#include <QString>
#include <QTextEdit>

namespace LineCheckerDisplayEffectHelper {
bool paintPlainTextEditWithChecker(QPainter& painter, QStyleOptionViewItem&& opt, const QString& textLF, const QSet<QString>& lineChecker);
QList<QTextEdit::ExtraSelection> updateHighlightsCore(QTextBlock block, const QSet<QString>& lineChecker);

bool paintLineEditWithChecker(QPainter& painter, QStyleOptionViewItem&& opt, const QString& text, const QSet<QString>& lineChecker);
void paintLineEditInEditor(QLineEdit* edit, QPainter& painter, const QSet<QString>& lineChecker);
}

#endif // LINECHECKERDISPLAYEFFECTHELPER_H
