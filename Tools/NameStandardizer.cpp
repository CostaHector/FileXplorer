#include "NameStandardizer.h"
#include "StudiosManager.h"
#include "JsonRenameRegex.h"
/*
‌ASCII码表（字典序核心区间）‌

‌控制字符‌：0-31及127（不可见字符）14

示例：退格(8)、换行(10)、回车(13)
‌符号区间‌：

基础符号：32-47（含空格、!"#$%&'()*+,-./）16
中间符号：58-64（:;<=>?@）、91-96（[\]^_`）、123-126（{|}~）16
‌数字区间‌：48-57

对应字符：'0'(48) 至 '9'(57)35
‌大写字母‌：65-90

对应字符：'A'(65) 至 'Z'(90)35
‌小写字母‌：97-122

对应字符：'a'(97) 至 'z'(122)23
‌特殊说明‌

大小写字母差值固定为32（如'A'=65 → 'a'=97）46
字典序优先级：控制符 < 符号 < 数字 < 大写字母 < 小写字母15

 */

namespace NameStandardizer {
const QRegularExpression SPACE_BEFORE_PUNCT{R"(\s+([,!]))"};
constexpr char FILENAME_STD_ORIGIN_SEPERATOR_CHAR{'-'};
const QString FILENAME_STD_ORIGIN_SEPERATOR{"-"};
const QString FILENAME_STD_ORIGIN_SEPERATOR_EXPAND{" - "};

QString StdFileName(QString fileName) {
  // 1) 字符级替换（非断行空格 / 非法字符 / 引号）
  fileName.replace("&quot;",  "\'");
  fileName.replace("&amp;", "&");
  fileName.replace("—", FILENAME_STD_ORIGIN_SEPERATOR);
  fileName.replace("…", "");

  using namespace JsonRenameRegex;
  fileName.replace(INVALID_CHARS_IN_FILENAME, " ");
  fileName.replace(INVALID_QUOTE_IN_FILENAME, "'");
  fileName.replace(QChar(0x00A0), ' ');
  fileName.replace(QChar(0x2007), ' ');  // FIGURE SPACE
  fileName.replace(QChar(0x202F), ' ');  // NARROW NO-BREAK SPACE
  fileName.replace(QChar(0x200B), "");   // ZERO WIDTH SPACE，直接删

  // 2) 空白+标点标准化； 连续空白
  fileName.replace(SPACE_BEFORE_PUNCT, "\\1 ");    // 标点前空格去掉、后补空格
  fileName.replace(CONTINOUS_SPACE_COMP, " ");     // 连续空格合并

  // 3) 去种子前缀
  fileName.remove(TORRENT_LEADING_STR_COMP);
  fileName = fileName.trimmed();

  // 4)
  // 所有括号 "-"
  // 空白连字符空白 "-"
  // 连续连字符 "-"
  // 连字符句号/空格句号 只保留句号
  // 前导连字符直接删除
  // 后导连字符直接删除
  fileName.replace(NON_LEADING_BRACKET_COMP, FILENAME_STD_ORIGIN_SEPERATOR);
  fileName.replace(SPACE_HYPEN_SPACE_COMP, FILENAME_STD_ORIGIN_SEPERATOR);
  fileName.replace(CONTINOUS_HYPEN_COMP, FILENAME_STD_ORIGIN_SEPERATOR);
  fileName.replace(HYPEN_OR_SPACE_END_WITH_DOT_COMP, ".");
  fileName.remove(LEADING_HYPEN_COMP);
  fileName.remove(TRAILING_HYPEN_COMP);

  // 5) 替换 还原 展开连字符为 FILENAME_STD_SEPERATOR 作为可视化分隔符
  fileName.replace(FILENAME_STD_ORIGIN_SEPERATOR_CHAR, FILENAME_STD_ORIGIN_SEPERATOR_EXPAND);

  // 6) trim
  fileName = fileName.trimmed();

  // Get standard Name
  const int barIndex = fileName.indexOf(FILENAME_STD_ORIGIN_SEPERATOR_CHAR);
  if (barIndex == -1 || barIndex == 0) {
    return fileName;
  }
  std::pair<int, int> vendorNameRange{-1, -1};
  static auto& psm = StudiosManager::getInst();
  QString stdVendorName = psm(fileName, vendorNameRange);
  if (stdVendorName.isEmpty() ) {
    return fileName;
  }
  fileName.replace(vendorNameRange.first, vendorNameRange.second - vendorNameRange.first, stdVendorName);
  return fileName;
}
}
