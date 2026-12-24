#include "NameStandardizer.h"
#include "StudiosManager.h"
#include "JsonRenameRegex.h"

const QRegularExpression stdCommaComp("\\s+,");
const QRegularExpression stdExclamationComp("\\s+!");

using namespace JSON_RENAME_REGEX;
QString NameStandardizer::operator()(QString aFileName) {
  // non-standard character
  aFileName.replace(QChar(0x00A0), QChar(' ')); // &nbsp in html
  QString& noInvalidChar = aFileName.replace(INVALID_CHARS_IN_FILENAME, " ");
  QString& noExtraSpaceComma = noInvalidChar.replace(stdCommaComp, ", ");
  QString& noExtraExclamationComma = noExtraSpaceComma.replace(stdExclamationComp, "! ");
  QString& noContiousSpace = noExtraExclamationComma.replace(CONTINOUS_SPACE_COMP, " ");
  QString& noInvalidQuote = noContiousSpace.replace(INVALID_QUOTE_IN_FILENAME, "'");

  QString& noLeadingStr = noInvalidQuote.remove(TORRENT_LEADING_STR_COMP);
  QString noLeadingBracket = noLeadingStr.trimmed().remove(LEADING_OPEN_BRACKET_COMP);

  QString& noBracket = noLeadingBracket.replace(NON_LEADING_BRACKET_COMP, "-");
  QString& standardStr = noBracket.replace(SPACE_HYPEN_SPACE_COMP, "-");
  QString& noContinousHypen = standardStr.replace(CONTINOUS_HYPEN_COMP, "-");

  QString& isloatedDot = noContinousHypen.replace(HYPEN_OR_SPACE_END_WITH_DOT_COMP, ".");
  QString& noHypenEnds = isloatedDot.remove(TRAILING_HYPEN_COMP);
  QString fileName = noHypenEnds.replace('-', " - ").trimmed();

  // Get standard Name
  const int barIndex = fileName.indexOf('-');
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
