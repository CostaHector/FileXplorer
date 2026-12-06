#include "RenameHelper.h"
#include "Logger.h"
#include "ItemsPileCategory.h"

namespace RenameHelper {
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
                           bool bUniqueExtCounter) {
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
  if (!bUniqueExtCounter) {                         // 不区分后缀, 统一计数
    const int val = startInd + suffixs.size() - 1;  // start 9, len 1, max index should be 9, not 10
    const int fieldWidth{GetDigitsCount(val)};
    // 补充0到fieldWidth位
    for (int i = 0; i < suffixs.size(); ++i) {
      numerizedNames.push_back(GetNameWithPatternIndex(baseName, namePattern, i + startInd, fieldWidth));
    }
    return numerizedNames;
  } else {  // 区分后缀, 独立计数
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
    return numerizedNames;
  }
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

}  // namespace RenameHelper
