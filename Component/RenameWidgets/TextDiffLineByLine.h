#ifndef TEXTDIFFLINEBYLINE_H
#define TEXTDIFFLINEBYLINE_H

#include <QSyntaxHighlighter>

namespace TextDiffLineByLine {
using TStartIndex2Length = std::pair<int, int>;

struct LineDiffResult {
  enum LineType { Same, Modified, Deleted, Added };
  // 只对 Modified 行有效;
  LineType type = Same;
  // pair: <startIndex, length>

  std::vector<TStartIndex2Length> leftWordDiffRanges;
  std::vector<TStartIndex2Length> rightWordDiffRanges;
};

class DiffHighlighter : public QSyntaxHighlighter {
public:
  enum Side { LeftSide, RightSide };
  explicit DiffHighlighter(QTextDocument *doc, Side side)
    : QSyntaxHighlighter(doc)
    , m_side(side) { }
  void setLineInfo(const std::vector<LineDiffResult> &info);

protected:
  void highlightBlock(const QString &text) override;

private:
  Side m_side;
  std::vector<LineDiffResult> m_lineInfo;
};

// 简单单词拆分： 按空白切分，保留空白位置信息
std::vector<std::pair<QString, int>> splitWordsWithOffset(const QString &line);
std::pair<std::vector<TStartIndex2Length>, std::vector<TStartIndex2Length>> wordDiff(const QString &lineA, const QString &lineB);

struct DiffApplier : public QObject {
public:
  explicit DiffApplier(QTextDocument *leftDoc, QTextDocument *rightDoc, QObject *parent)
    : QObject{parent} {
    m_hlLeft = new DiffHighlighter(leftDoc, DiffHighlighter::LeftSide);
    m_hlRight = new DiffHighlighter(rightDoc, DiffHighlighter::RightSide);
  }
  void onContentsChanged(const QStringList &leftLines, const QStringList &rightLines);

private:
  void computeDiff(const QStringList &leftLines, const QStringList &rightLines);

  DiffHighlighter *m_hlLeft = nullptr;
  DiffHighlighter *m_hlRight = nullptr;
  std::vector<LineDiffResult> m_leftInfo;
  std::vector<LineDiffResult> m_rightInfo;
};

}

#endif // TEXTDIFFLINEBYLINE_H
