#include "StudiosManager.h"
#include "FileTool.h"
#include "JsonRenameRegex.h"
#include "Logger.h"

template class SingletonManager<StudiosManager, TVendorInfoData>;

constexpr int StudiosManager::MAX_WORDS_IN_A_VENDOR;

#ifndef RUNNING_UNIT_TESTS
#include "SystemPath.h"
StudiosManager::StudiosManager() {
  InitializeImpl(SystemPath::GetVendorsNameConvertTableFilePath(), SystemPath::GetVendorsAcceptMononymListFilePath());
}
#else
StudiosManager::StudiosManager() = default;
#endif

void StudiosManager::InitializeImpl(const QString& path, const QString& mononymPath) {
  mLocalFilePath = path;
  mLocalMononymFilePath = mononymPath;
  ProStudioMap() = ReadOut();
}

TNameConverterTbl StudiosManager::ReadOutVendorNameConvert(const QString& contentsLF) {
  TNameConverterTbl vendorNameConverter;
  for (const QString& line: contentsLF.split('\n')) {
    if (line.isEmpty()) {
      continue;
    }
    int tabKeyInd = line.indexOf('\t');
    if (tabKeyInd == -1) {
      LOG_W("line[%s] invalid", qPrintable(line));
      continue;
    }
    // (原名小写, 标准名大小写敏感)
    const QString befName = line.left(tabKeyInd).toLower();
    vendorNameConverter[befName] = line.mid(tabKeyInd + 1);
  }
  return vendorNameConverter;
}

TNameAllowMononymSet StudiosManager::ReadOutVendorNameAllowMononymActor(const QString& contentsLF) {
  TNameAllowMononymSet vendorNameAllowMononymActor;
  for (const QString& name: contentsLF.split('\n')) {
    if (name.isEmpty()) {
      continue;
    }
    vendorNameAllowMononymActor.insert(name.toLower());
  }
  return vendorNameAllowMononymActor;
}

TVendorInfoData StudiosManager::ReadOut() const {
  return {
      ReadOutVendorNameConvert(FileTool::StringTextReader(mLocalFilePath)),
      ReadOutVendorNameAllowMononymActor(FileTool::StringTextReader(mLocalMononymFilePath))
  };
}

std::pair<int, int> StudiosManager::ForceReloadImpl() {
  const int befStudioCnt = ProStudioMap().countNameConvert(), befMononymStudioCnt = ProStudioMap().countNameAllowMononym();
  ProStudioMap() = StudiosManager::ReadOut();
  const int aftStudioCnt = ProStudioMap().countNameConvert(), afterMononymStudioCnt = ProStudioMap().countNameAllowMononym();
  LOG_D("studio: %d->%d, mononym studio: %d->%d", befStudioCnt, aftStudioCnt, befMononymStudioCnt, afterMononymStudioCnt);
  return std::make_pair(aftStudioCnt - befStudioCnt, afterMononymStudioCnt - befMononymStudioCnt);
}

int StudiosManager::StudioIncrement(TNameConverterTbl& increments, const QString& stdStudioName) {
  int cnt{0};
  for (const QString& coarseStudioName : GetCoarseStudioNames(stdStudioName)) {
    if (coarseStudioName.isEmpty()) {
      continue;
    }
    auto it = ProStudioMap().nameConverterTbl.find(coarseStudioName);
    if (it != ProStudioMap().nameConverterTbl.cend()) {
      continue;
    }
    increments[coarseStudioName] = stdStudioName;
    ProStudioMap().nameConverterTbl[coarseStudioName] = stdStudioName;
    ProStudioMap().stdNameSet.insert(stdStudioName);
    ++cnt;
  }
  return cnt;
}

int StudiosManager::WriteIntoLocalDictionaryFiles(const TNameConverterTbl& increments) const {
  if (increments.isEmpty()) {
    LOG_D("Empty increments, skip writing.");
    return 0;
  }
  QString buffer;
  buffer.reserve(increments.size() * 64);
  for (auto it = increments.constBegin(); it != increments.constEnd(); ++it) {
    buffer += it.key();
    buffer += '\t';
    buffer += it.value();
    buffer += '\n';
  }
  const bool bWriteResult = FileTool::StringTextWriter(mLocalFilePath, buffer,
                                                       QIODevice::OpenModeFlag::WriteOnly | QIODevice::OpenModeFlag::Append /*不可用Text*/);
  LOG_D("Write %d studio items into file[%s], bResult:%d", increments.size(), qPrintable(mLocalFilePath), bWriteResult);
  return increments.size();
}

QSet<QString> StudiosManager::GetCoarseStudioNames(QString standardPs) const {
  // input: "RealMadridFC"
  // output:
  // realmadridfc  =>  pslower
  // real madrid fc => psWithSpaceLower
  using namespace JSON_RENAME_REGEX;
  const QString& pslower = standardPs.toLower();
  const QString& psWithSpaceLower = standardPs                                         //
                                        .replace(SPLIT_BY_UPPERCASE_COMP1, "\\1 \\2")  //
                                        .replace(SPLIT_BY_UPPERCASE_COMP2, "\\1 \\2")  //
                                        .toLower();                                    //
  return {pslower, psWithSpaceLower};
}

bool IsNameWordChar(QChar ch) {
  return ch.isLetterOrNumber() || ch == '@' || ch == '_' || ch == '\'';
}

QString RmvBelongLetter(const QString& word) {
  QString s = word.trimmed();
  if (s.endsWith("'s")) {
    s.chop(2);
  } else if (s.endsWith("'")) {
    s.chop(1);
  }
  return s;
}

QString StudiosManager::DeductVendorFallback(const QString& sentence, int minWords, int maxWords, std::pair<int, int>& vendorRange) const {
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

  static const QSet<QString> ONE_WORD_VENDOR_BLACKLIST{
      "ad",
      "ai",
      "am",
      "ba",
      "bd",
      "bg",
      "cb",
      "cc",
      "cf",
      "ch",
      "ck",
      "da",
      "df",
      "dl",
      "do",
      "ds",
      "dt",
      "eb",
      "ev",
      "ew",
      "fm",
      "fs",
      "hd",
      "hh",
      "hs",
      "id",
      "im",
      "kb",
      "le",
      "ll",
      "lm",
      "lr",
      "ls",
      "nd",
      "nk",
      "np",
      "ns",
      "of",
      "pf",
      "pn",
      "ps",
      "rb",
      "rd",
      "rr",
      "rs",
      "sc",
      "sh",
      "ss",
      "su",
      "sx",
      "tf",
      "tm",
      "tt",
      "wh",
      "cam",
      "can",
      "his",
      "map",
      "men",
      "mom",
      "rar"};

  const int N = spans.size();
  for (int i = 0; i < N; ++i) {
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
      if (window == 1 && ONE_WORD_VENDOR_BLACKLIST.contains(key.toLower())) {
        continue;
      }
      const auto foundIt = ProStudioMap().nameConverterTbl.constFind(key.toLower());
      if (foundIt == ProStudioMap().nameConverterTbl.constEnd()) {
        continue;
      }
      vendorRange = std::make_pair(spans[i].first, spans[i + window - 1].second);
      return foundIt.value();
    }
  }

  return ""; // not in table
}

QString StudiosManager::DeductVendorInSpecialSection(const QString& sentence, std::pair<int, int>& vendorRange) const {
  QString fileName = sentence;
  fileName.remove(JSON_RENAME_REGEX::TORRENT_LEADING_STR_COMP);   // remove [FFL], [FL], [GT]
  fileName.remove(JSON_RENAME_REGEX::LEADING_OPEN_BRACKET_COMP);  // remove open braces [({
  fileName.replace(JSON_RENAME_REGEX::NON_LEADING_BRACKET_COMP, "-");
  fileName = fileName.trimmed();

  QString stdVendor;
  static const auto IsThisTheVendor = [] (const QString& sentence, QString vendorCoarse, const TNameConverterTbl& tbl, std::pair<int, int>& vendorRange, QString& stdVendor) -> bool {
    const auto foundIt = tbl.constFind(vendorCoarse.toLower());
    if (foundIt == tbl.constEnd()) {
      return false;
    }
    const int start = sentence.indexOf(vendorCoarse);
    if (start == -1) {
      return false;
    }
    const int end = start + vendorCoarse.size();
    vendorRange = std::make_pair(start, end);
    stdVendor = foundIt.value();
    return true;
  };

  // 尝试在首段中查找
  const int firstHypenIndex{fileName.indexOf('-')};
  if (firstHypenIndex != -1) {
    const QString vendorCoarse = fileName.left(firstHypenIndex).trimmed();
    if (IsThisTheVendor(sentence, vendorCoarse, ProStudioMap().nameConverterTbl, vendorRange, stdVendor)) {
      return stdVendor;
    }
  }
  // 尝试在DVD前查找
  const int firstDVDIndex{fileName.indexOf("DVD", Qt::CaseInsensitive)};
  if (firstDVDIndex != -1) {
    int hypenBeforeDVD = fileName.lastIndexOf('-', firstDVDIndex - 1);
    if (hypenBeforeDVD == -1) {
      hypenBeforeDVD = 0;
    } else {
      hypenBeforeDVD += 1; // "- Vendor DVD"
    }
    const QString vendorCoarse = fileName.mid(hypenBeforeDVD, firstDVDIndex - hypenBeforeDVD).trimmed();
    if (IsThisTheVendor(sentence, vendorCoarse, ProStudioMap().nameConverterTbl, vendorRange, stdVendor)) {
      return stdVendor;
    }
  }
  return "";
}

QString StudiosManager::operator()(const QString& sentence, std::pair<int, int>& vendorRange) const {
  vendorRange = std::make_pair(-1, -1);

  QString deductVendor;
  // 优先从首段中获取 vendor, 其次从DVD前获取 vendor
  deductVendor = DeductVendorInSpecialSection(sentence, vendorRange);
  if (!deductVendor.isEmpty()) {
    return deductVendor;
  }
  // 都没有找到后回退到滑窗贪心查找 优先找到词数最多的vendor
  return DeductVendorFallback(sentence, 1, MAX_WORDS_IN_A_VENDOR, vendorRange);
}

bool StudiosManager::isStudioAlloweMononymActor(const QString& studioName) const {
  return ProStudioMap().nameAllowMononymSet.contains(studioName.toLower());
}
