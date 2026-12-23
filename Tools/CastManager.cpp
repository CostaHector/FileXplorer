#include "CastManager.h"
#include "FileTool.h"
#include "JsonRenameRegex.h"
#include "RenameHelper.h"
#include "Logger.h"

template class SingletonManager<CastManager, TCastInfoData>;

#ifndef RUNNING_UNIT_TESTS
#include "SystemPath.h"
CastManager::CastManager() {
  InitializeImpl(SystemPath::GetActorsListFilePath(), "");
}
#else
CastManager::CastManager() = default;
#endif

void CastManager::InitializeImpl(const QString& path, const QString& /*blackPath*/) {
  mLocalFilePath = path;
  CastSet() = ReadOut();
  LOG_D("%d actors read out", CastSet().size());
}

TCastInfoData CastManager::ReadOutAllActors(const QString& contentsLF) {
  TCastInfoData allActorsSet;
  for (const QString& ln: contentsLF.split('\n')) {
    if (ln.isEmpty()) {
      continue;
    }
    allActorsSet.insert(ln.toLower());
  }
  return allActorsSet;
}
TCastInfoData CastManager::ReadOut() const {
  return ReadOutAllActors(FileTool::StringTextReader(mLocalFilePath));
}

std::pair<int, int> CastManager::ForceReloadImpl() {
  const int befActorsCnt{CastSet().size()};
  CastSet() = ReadOut();
  const int aftActosCnt{CastSet().size()};
  LOG_D("actors:%d->%d", befActorsCnt, aftActosCnt);
  return std::make_pair(aftActosCnt - befActorsCnt, 0);
}

TCastInfoData CastManager::ActorIncrement(const TCastInfoData& allActors) {
  TCastInfoData increments = allActors;
  increments -= CastSet();
  CastSet() += increments;
  return increments;
}

int CastManager::WriteIntoLocalDictionaryFiles(const TCastInfoData& increments) const {
  if (increments.isEmpty()) {
    LOG_D("Empty increments, skip writing.");
    return 0;
  }

  QString buffer;
  buffer.reserve(increments.size() * 32);
  for (const QString& item : increments) {
    buffer.append(item).append('\n');
  }
  const bool bWriteResult = FileTool::StringTextWriter(mLocalFilePath, buffer, //
                                                       QIODevice::OpenModeFlag::WriteOnly | QIODevice::OpenModeFlag::Append /*不可用Text*/);
  LOG_D("Write %d cast items into file[%s], bResult:%d", increments.size(), qPrintable(mLocalFilePath), bWriteResult);
  return increments.size();
}

CastManager::TActorNameCategory CastManager::GetActorNameClass(const QString& actorName) {
  // 有空格 -> MULTI_WORD_ACCEPT
  // 无空格:
  // 1. 有中文,日文或者其它编码
  // 2. 有特殊字符@_.0123456789
  // 3. 长度足够长(>=12)
  // 其它: INVALID
  if (actorName.isEmpty()) {
    return INVALID;
  }

  // 有空格 -> 多词人名
  if (actorName.contains(QLatin1Char(' '))) {
    return MULTI_WORD_ACCEPT;
  }

  // 含非 ASCII 字符（中文、日文等） -> 单词名
  for (const QChar ch : actorName) {
    if (ch.unicode() > 0x7F) {
      return MONONYM_NON_ASCII;
    }
  }

  // 含特殊字符 @ _ . 或数字 -> 单词名
  static const QRegularExpression kSpecialCharOrDigit{QStringLiteral(R"([@_.0-9])")};
  if (actorName.contains(kSpecialCharOrDigit)) {
    return MONONYM_SPEICAIL_CHAR;
  }

  // 足够长 -> 单词名
  static constexpr int kEffectiveNameMinLength = 12;
  if (actorName.size() >= kEffectiveNameMinLength) {
    return MONONYM_LONG_ENOUGH;
  }

  return MONONYM_DEPEND_ON_VENDOR;
}

bool CastManager::IsNameAccept(const QString& actorName, bool bVendorAllowMononym, int switches) const {
  const auto tpe = GetActorNameClass(actorName);
  if ((tpe & switches) == 0) {
    return false;
  }
  if (tpe == MONONYM_DEPEND_ON_VENDOR) {
    return bVendorAllowMononym && CastSet().contains(actorName.toLower());
  }
  return CastSet().contains(actorName.toLower());
}

QStringList CastManager::SplitSentence(QString sentence) {
  if (sentence.isEmpty()) {
    return {};
  }
  using namespace JSON_RENAME_REGEX;
  sentence.replace(DISCRAD_LETTER_COMP, " ");
  sentence.replace(AND_COMP, " ");
  sentence.remove(RESOLUTION_COMP);
  return sentence.split(AT_LEAST_1_SPACE_COMP, Qt::SplitBehaviorFlags::SkipEmptyParts);
}

QStringList CastManager::operator()(const QString& sentence, bool bVendorAllowMononym, int actorNameAcceptSwitch) const {
  if (sentence.isEmpty()) {
    return {};
  }
  const QStringList words = SplitSentence(sentence);
  if (words.isEmpty()) {
    return {};
  }
  QStringList actorsList;
  int i = 0;
  const int N = words.size();
  while (i < N) {
    if (i < N - 2) {
      const QString& w3 = words[i] + " " + words[i + 1] + " " + RenameHelper::RmvBelongLetter(words[i + 2]);
      if (CastSet().contains(w3.toLower())) {
        actorsList.append(w3);
        i += 3;
        continue;
      }
    }
    if (i < N - 1) {
      const QString& w2 = words[i] + " " + RenameHelper::RmvBelongLetter(words[i + 1]);
      if (CastSet().contains(w2.toLower())) {
        actorsList.append(w2);
        i += 2;
        continue;
      }
    }

    const QString& w1 = RenameHelper::RmvBelongLetter(words[i]);
    if (IsNameAccept(w1, bVendorAllowMononym, actorNameAcceptSwitch)) {
      actorsList.append(w1);
      i += 1;
      continue;
    }
    ++i;
  }
  std::sort(actorsList.begin(), actorsList.end());
  actorsList.erase(std::unique(actorsList.begin(), actorsList.end()), actorsList.end());
  return actorsList;
}
