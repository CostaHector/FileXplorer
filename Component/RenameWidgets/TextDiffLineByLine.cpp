#include "TextDiffLineByLine.h"

namespace TextDiffLineByLine{
// 把一行拆成：(单词, 起始偏移)，包含空白
std::vector<std::pair<QString, int>> splitWordsWithOffset(const QString &line) {
  std::vector<std::pair<QString, int>> out;
  int i = 0;
  while (i < line.size()) {
    if (line[i].isSpace()) {
      int start = i;
      while (i < line.size() && line[i].isSpace())
        ++i;
      out.emplace_back(line.mid(start, i - start), start);
    } else {
      int start = i;
      while (i < line.size() && !line[i].isSpace())
        ++i;
      out.emplace_back(line.mid(start, i - start), start);
    }
  }
  return out;
}

// 简易 LCS 单词 diff，输出两边需要标记的区间
std::pair<std::vector<TStartIndex2Length>, std::vector<TStartIndex2Length>> wordDiff(const QString &lineA, const QString &lineB) {
  auto wa = splitWordsWithOffset(lineA);
  auto wb = splitWordsWithOffset(lineB);
  int n = static_cast<int>(wa.size());
  int m = static_cast<int>(wb.size());
  std::vector<std::vector<int>> dp(n + 1, std::vector<int>(m + 1, 0));

  for (int i = 1; i <= n; ++i) {
    for (int j = 1; j <= m; ++j) {
      if (wa[i - 1].first == wb[j - 1].first)
        dp[i][j] = dp[i - 1][j - 1] + 1;
      else
        dp[i][j] = std::max(dp[i - 1][j], dp[i][j - 1]);
    }
  }

  std::vector<TStartIndex2Length> diffA;
  std::vector<TStartIndex2Length> diffB;
  int i = n, j = m;
  while (i > 0 || j > 0) {
    if (i > 0 && j > 0 && wa[i - 1].first == wb[j - 1].first) {
      --i;
      --j;
    } else if (j > 0 && (i == 0 || dp[i][j - 1] >= dp[i - 1][j])) {
      auto &w = wb[j - 1];
      diffB.emplace_back(w.second, w.first.size());
      --j;
    } else {
      auto &w = wa[i - 1];
      diffA.emplace_back(w.second, w.first.size());
      --i;
    }
  }

  std::reverse(diffA.begin(), diffA.end());
  std::reverse(diffB.begin(), diffB.end());
  return std::make_pair(diffA, diffB);
}

void DiffApplier::onContentsChanged(const QStringList &leftLines, const QStringList &rightLines) {
  computeDiff(leftLines, rightLines);
  if (!m_leftInfo.empty()) {
    m_hlLeft->setLineInfo(m_leftInfo);
  }
  if (!m_rightInfo.empty()) {
    m_hlRight->setLineInfo(m_rightInfo);
  }
}

void DiffApplier::computeDiff(const QStringList &leftLines, const QStringList &rightLines) {
  int maxLine = qMax(leftLines.size(), rightLines.size());
  m_leftInfo.clear();
  m_rightInfo.clear();
  m_leftInfo.reserve(maxLine);
  m_rightInfo.reserve(maxLine);

  for (int i = 0; i < maxLine; ++i) {
    bool hasL = i < leftLines.size();
    bool hasR = i < rightLines.size();
    LineDiffResult liL, liR;

    if (hasL && hasR) {
      const QString &l = leftLines[i];
      const QString &r = rightLines[i];
      if (l == r) {
        liL.type = LineDiffResult::Same;
        liR.type = LineDiffResult::Same;
      } else {
        liL.type = LineDiffResult::Modified;
        liR.type = LineDiffResult::Modified;
        std::tie(liL.leftWordDiffRanges, liR.rightWordDiffRanges) = wordDiff(l, r);
      }
    } else if (hasL) {
      liL.type = LineDiffResult::Deleted;
      liR.type = LineDiffResult::Same;
    } else {
      liL.type = LineDiffResult::Same;
      liR.type = LineDiffResult::Added;
    }
    m_leftInfo.push_back(liL);
    m_rightInfo.push_back(liR);
  }
}

void DiffHighlighter::setLineInfo(const std::vector<LineDiffResult> &info) {
  m_lineInfo = info;
  rehighlight();
}

void DiffHighlighter::highlightBlock(const QString &text) {
  const int lineNo = currentBlock().blockNumber();
  if (lineNo < 0 || lineNo >= static_cast<int>(m_lineInfo.size())) {
    return;
  }
  const auto &d = m_lineInfo[lineNo];

  QTextCharFormat delFmt;
  delFmt.setBackground(QColor(255, 224, 224));
  QTextCharFormat addFmt;
  addFmt.setBackground(QColor(224, 255, 224));
  QTextCharFormat modLineFmt;
  modLineFmt.setBackground(QColor(255, 248, 200));

  if (d.type == LineDiffResult::Deleted) {
    setFormat(0, text.size(), delFmt);
    return;
  }
  if (d.type == LineDiffResult::Added) {
    setFormat(0, text.size(), addFmt);
    return;
  }
  if (d.type == LineDiffResult::Same) {
    return;
  }

  // 可选： 有修改行整行底色
  // setFormat(0, text.size(), modLineFmt);

  // Modified
  const std::vector<TStartIndex2Length> *ranges = nullptr;
  const QTextCharFormat *fmt = nullptr;

  if (m_side == LeftSide) {
    ranges = &d.leftWordDiffRanges;
    fmt = &delFmt;
  } else {
    ranges = &d.rightWordDiffRanges;
    fmt = &addFmt;
  }

  for (const TStartIndex2Length &pr : *ranges) {
    int pos = pr.first;
    int len = pr.second;
    if (pos >= 0 && pos + len <= text.size()) {
      setFormat(pos, len, *fmt);
    }
  }
}
}
