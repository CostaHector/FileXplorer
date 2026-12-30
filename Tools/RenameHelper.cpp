#include "RenameHelper.h"
#include "Logger.h"
#include "ItemsPileCategory.h"

namespace RenameHelper {
QString RmvBelongLetter(const QString& word) {
  QString s = word.trimmed();
  if (s.endsWith("'s")) {
    s.chop(2);
  } else if (s.endsWith("'")) {
    s.chop(1);
  }
  return s;
}

bool IsNameWordChar(QChar ch) {
  return ch.isLetterOrNumber() || ch == '@' || ch == '_' || ch == '\'';
}

QStringList SpecialDigitReplace2Char(const QStringList& replaceeList) {
  if (replaceeList.isEmpty()) {
    return {};
  }
  QStringList replacedLst;
  replacedLst.reserve(replaceeList.size());
  for (QString s : replaceeList) {
    s.replace(QChar{'4'}, 'a');
    s.replace(QChar{'0'}, 'o');
    s.replace(QChar{'1'}, 'i');
    replacedLst.append(std::move(s));
  }
  return replacedLst;
}

QStringList ReplaceRename(const QStringList& replaceeList, const QString& oldString, const QString& newString, bool bCaseSensitive) {
  if (replaceeList.isEmpty()) {
    return {};
  }
  if (oldString.isEmpty()) {
    return {};
  }
  if (oldString == newString) {
    return replaceeList;
  }
  QStringList replacedLst{replaceeList};
  const Qt::CaseSensitivity cs{bCaseSensitive ? Qt::CaseSensitivity::CaseSensitive : Qt::CaseSensitivity::CaseInsensitive};
  for (QString& s : replacedLst) {
    s.replace(oldString, newString, cs);
  }
  return replacedLst;
}

QStringList ReplaceRename(const QStringList& replaceeList, const QRegularExpression& repRegex, const QString& newString) {
  if (replaceeList.isEmpty()) {
    return {};
  }
  if (!repRegex.isValid()) {
    return {};
  }
  if (repRegex.pattern().isEmpty()) {
    return {};
  }
  QStringList replacedLst{replaceeList};
  for (QString& s : replacedLst) {
    s.replace(repRegex, newString);
  }
  return replacedLst;
}

int GetDigitsCount(int number) {
  int fieldWidth{0};
  while (number != 0) {
    number /= 10;
    ++fieldWidth;
  }
  return fieldWidth;
}

QString GetNameWithPatternIndex(const QString& baseName, const QString& namePattern, int index, int fieldWidth) {
  return baseName + namePattern.arg(index, fieldWidth, 10, QChar{'0'});
}

QStringList NumerizeRename(const QStringList& replaceeList,
                           const QStringList& suffixs,
                           const QString& baseName,
                           const int startInd,
                           const QString& namePattern,
                           bool bCounterExtByExt) {
  if (replaceeList.isEmpty()) {
    return {};
  }
  if (replaceeList.size() == 1) {  // no need add number
    return {baseName};
  }

  if (!namePattern.contains("%1")) {
    LOG_W("namePattern[%s] must contain at least one '%%1'", qPrintable(namePattern));
    return {};
  }

  QStringList numerizedNames;
  numerizedNames.reserve(suffixs.size());
  if (bCounterExtByExt) {  // 按照后缀, 独立计数
    QMap<QString, int> sufCntMap;
    for (const QString& suf : suffixs) {
      auto extIt = sufCntMap.find(suf);
      if (extIt != sufCntMap.end()) {
        ++extIt.value();
      } else {
        sufCntMap[suf] = 1;
      }
    }
    QMap<QString, int> sufCurIndex;  // each extension no. start
    QMap<QString, int> suf2fieldWidth;
    for (auto ext2Cnt = sufCntMap.cbegin(); ext2Cnt != sufCntMap.cend(); ++ext2Cnt) {
      if (ext2Cnt.value() <= 1) {
        continue;
      }
      sufCurIndex[ext2Cnt.key()] = startInd;
      const int val = startInd + ext2Cnt.value() - 1;  // start 9, len 1, max index should be 9, not 10
      const int fieldWidth{GetDigitsCount(val)};
      suf2fieldWidth[ext2Cnt.key()] = fieldWidth;
    }
    for (const QString& suf : suffixs) {
      if (!sufCurIndex.contains(suf)) {  // no need to no. because this extension count <= 1
        numerizedNames.append(baseName);
        continue;
      }
      numerizedNames.append(GetNameWithPatternIndex(baseName, namePattern, sufCurIndex[suf], suf2fieldWidth[suf]));
      sufCurIndex[suf] += 1;
    }
  } else {                // 不区分后缀统一计数
    const int val = startInd + suffixs.size() - 1;  // start 9, len 1, max index should be 9, not 10
    const int fieldWidth{GetDigitsCount(val)};
    // 补充0到fieldWidth位
    for (int i = 0; i < suffixs.size(); ++i) {
      numerizedNames.push_back(GetNameWithPatternIndex(baseName, namePattern, i + startInd, fieldWidth));
    }
  }
  return numerizedNames;
}

/// @par insertAt: >=0 代表在指定位置插入, <0 代表在末尾编号前插入, 没有编号时则在末尾插入
QStringList InsertRename(const QStringList& replaceeList, const QString& insertString, const int insertAt) {
  if (replaceeList.isEmpty()) {
    return {};
  }
  if (insertString.isEmpty()) {
    return replaceeList;
  }
  QStringList afterInsert;
  if (insertAt < 0) {
    // 末尾编号前
    QRegularExpressionMatch matchResult;
    for (const QString& replacee : replaceeList) {
      matchResult = ItemsPileCategory::IMG_PILE_NAME_PATTERN_STRICT.match(replacee);
      int realInsertAt = matchResult.hasMatch() ? matchResult.captured(1).size() : replacee.size();
      afterInsert.append(replacee.left(realInsertAt) + insertString + replacee.mid(realInsertAt));
    }
  } else {
    for (const QString& replacee : replaceeList) {
      int realInsertAt = (insertAt > replacee.size()) ? replacee.size() : insertAt;
      afterInsert.append(replacee.left(realInsertAt) + insertString + replacee.mid(realInsertAt));
    }
  }
  return afterInsert;
}

QStringList PrependParentFolderNameToFileName(const QStringList& parentFolders, const QStringList& completeNames, const QStringList& suffixs) {
  const int N1 = parentFolders.size();
  const int N2 = completeNames.size();
  const int N3 = suffixs.size();
  if (N1 == 0) {
    return {};
  }
  if (N1 != N2 || N2 != N3) {
    return {};
  }
  QStringList ansNames;
  ansNames.reserve(N1);
  for (int i = 0; i < parentFolders.size(); ++i) {
    if (suffixs[i].isEmpty()) {  // only works for files
      ansNames.push_back(completeNames[i]);
      continue;
    }
    int startIndex = 0, len = parentFolders[i].size();
    if (parentFolders[i].startsWith('/')) {
      ++startIndex;
      --len;
    }
    if (parentFolders[i].endsWith('/')) {
      --len;
    }
    QString prepath = parentFolders[i].mid(startIndex, len);
    prepath.replace('/', ' ');
    if (prepath.isEmpty()) {
      ansNames.append(completeNames[i]);  // not parent folder
    } else {
      ansNames.push_back(prepath + ' ' + completeNames[i]);
    }
  }
  return ansNames;
}

QString SecondaryName2PrimaryName(const QString& sentence, int minWords, int maxWords, const QHash<QString, QString>& secondary2primary) {
  if (sentence.isEmpty() || maxWords <= 0 || minWords <= 0 || minWords > maxWords || secondary2primary.isEmpty()) {
    return sentence;
  }

  // 1) 切词，保留每个词在原文中的位置，分隔符原样不动
  QList<QPair<int, int>> spans;   // 词 [begin, end)
  int tokenBegin = -1;
  for (int i = 0; i < sentence.size(); ++i) {
    if (IsNameWordChar(sentence.at(i))) {
      if (tokenBegin < 0) {
        tokenBegin = i;
      }
    } else if (tokenBegin >= 0) {
      spans.append(qMakePair(tokenBegin, i));
      tokenBegin = -1;
    }
  }
  if (tokenBegin >= 0) {
    spans.append(qMakePair(tokenBegin, sentence.size()));
  }
  if (spans.isEmpty()) {
    return sentence;
  }

  const int N = spans.size();
  QString out;
  out.reserve(sentence.size() + 32);
  int lastEnd = 0;
  int i = 0;
  while (i < N) {
    bool replaced = false;
    const int maxWindow = qMin(maxWords, N - i);
    for (int window = maxWindow; window >= minWords; --window) {
      // 2) 组 key：只有末词剥所有格，其余原样；整体小写后查表
      QString key;
      QString belongSuffix;
      for (int k = i; k < i + window; ++k) {
        const QString token = sentence.mid(spans[k].first, spans[k].second - spans[k].first);
        const bool isLast = (k == i + window - 1);
        const QString word = isLast ? RmvBelongLetter(token) : token;
        if (isLast) {
          belongSuffix = token.mid(word.size());   // "'s" 或 "'"，词内无空白故 trimmed 不影响
        }
        if (!key.isEmpty()) {
          key += ' ';
        }
        key += word;
      }
      const auto foundIt = secondary2primary.constFind(key.toLower());
      if (foundIt == secondary2primary.constEnd()) {
        continue;
      }
      const QString& primary = foundIt.value();
      if (primary.isEmpty() || key == primary) {
        // 空值/自映射不改
        continue;
      }

      // 3) 覆盖整段（含末词的撇号），所有格后缀接在主名之后
      out += sentence.mid(lastEnd, spans[i].first - lastEnd);
      out += primary;
      out += belongSuffix;
      lastEnd = spans[i + window - 1].second;
      i += window;
      replaced = true;
      break;
    }
    if (!replaced) {
      ++i;
    }
  }
  out += sentence.mid(lastEnd);
  return out;
}

QStringList ReplaceSecondaryNameByPrimaryName(const QStringList& replaceeList, int minWords, int maxWords, const QHash<QString, QString>& secondary2primary) {
  if (replaceeList.isEmpty() || maxWords <= 0 || minWords <= 0 || minWords > maxWords || secondary2primary.isEmpty()) {
    return replaceeList;
  }
  QStringList primaryNames;
  primaryNames.reserve(replaceeList.size());
  for (const QString& replacee: replaceeList) {
    const QString primaryName = SecondaryName2PrimaryName(replacee, minWords, maxWords, secondary2primary);
    primaryNames.push_back(primaryName);
  }
  return primaryNames;
}

}  // namespace RenameHelper
