#ifndef RENAMERKEY_H
#define RENAMERKEY_H

#include "KV.h"

namespace RenamerKey {
using namespace GeneralDataType;
using namespace RawVariant;
using namespace ValueChecker;
constexpr KV INCLUDING_RELATED_FILES{"RenamerKey/INCLUDING_RELATED_FILES", Var{false}, GeneralDataType::Type::PLAIN_BOOL, GeneralBoolChecker};
constexpr KV NAME_EXT_INDEPENDENT{"RenamerKey/NAME_EXT_INDEPENDENT", Var{true}, GeneralDataType::Type::PLAIN_BOOL, GeneralBoolChecker};
constexpr KV INCLUDING_DIR{"RenamerKey/INCLUDING_DIR", Var{false}, GeneralDataType::Type::PLAIN_BOOL, GeneralBoolChecker};
constexpr KV INS_OLD_STR_LIST{"RenamerKey/INS_OLD_STR_LIST", //
                              Var{"\n"                       // insert nothing
                                  "BB\n"
                                  "- 360p\n"
                                  "- 480p\n"
                                  "- 516p\n"
                                  "- 720p\n"
                                  "- 1080p\n"
                                  "- 4K\n"
                                  "- FHD\n"
                                  // insert new items before me
                                  "- UHD"},                          //
                              GeneralDataType::Type::MULTI_LINE_STR, //
                              GeneralCStrChecker};
constexpr KV REP_OLD_STR_LIST{"RenamerKey/REP_OLD_STR_LIST",    //
                              Var{"\n"                          // replace nothing
                                  "\\s\\s+\n"                   // used for remove extra continous space
                                  "([a-z])([A-Z])\n"            // aA. used for add space between lowercase and uppercase
                                  "(\\d{4})(\\d{2})(\\d{2})\n"  // 19700101->1970-01-01. used for date add hypen
                                  "(\\d{4}) - (\\d{2}) - (\\d{2})\n"
                                  "BB\n"
                                  "- 360p\n"
                                  "- 480p\n"
                                  "- 516p\n"
                                  "- 720p\n"
                                  "- 1080p\n"
                                  // insert new items before me
                                  "- 2160p"},                        //
                              GeneralDataType::Type::MULTI_LINE_STR, //
                              GeneralCStrChecker};
constexpr KV NEW_STR_LIST{"RenamerKey/NEW_STR_LIST", //
                          Var{"\n"                   // replaced with empty(i.e. delete)
                              " \n"                  // replaced with single space
                              "\\1 \\2\n"            // used for add space
                              "\\1\\2\\3\n"    // used for date
                              "\\1 - \\2 - \\3\n"    // used for date
                              "HD\n"
                              "FHD\n"
                              // insert new items before me
                              "UHD"},
                          GeneralDataType::Type::MULTI_LINE_STR, //
                          GeneralCStrChecker};
constexpr KV OLD_STR_DEFAULT_MODE_SELECT{"RenamerKey/OLD_STR_DEFAULT_MODE_SELECT", Var{0}, GeneralDataType::Type::RANGE_INT, GeneralIntRangeChecker<0, 100>};
constexpr KV INSERT_INDEXES_LIST{"RenamerKey/INSERT_INDEXES_LIST", //
                                 Var{"0\n"                         // insert at index 0
                                     "260\n"                       // insert after back
                                     "-1\n"                        // insert before the trailing number
                                     // insert new items before me
                                     "100"},                            //
                                 GeneralDataType::Type::MULTI_LINE_STR, //
                                 GeneralCStrChecker};
constexpr KV CHOP_POSTFIX_ENABLED{"RenamerKey/CHOP_POSTFIX", Var{false}, GeneralDataType::Type::PLAIN_BOOL, GeneralBoolChecker};
constexpr KV ARRANGE_SECTION_INDEX{"RenamerKey/ARRANGE_SECTION_INDEX", Var{"1,2"}, GeneralDataType::Type::PLAIN_STR, GeneralCStrChecker};
constexpr KV REPLACE_CASE_SENSITIVE{"RenamerKey/REPLACE_CASE_SENSITIVE", Var{true}, GeneralDataType::Type::PLAIN_BOOL, GeneralBoolChecker};
constexpr KV REGEX_ENABLED{"RenamerKey/REGEX_ENABLED", Var{false}, GeneralDataType::Type::PLAIN_BOOL, GeneralBoolChecker};

constexpr KV NUMERIAZER_PER_EXT_COUNTER{"RenamerKey/NUMERIAZER_PER_EXT_COUNTER", Var{true}, GeneralDataType::Type::PLAIN_BOOL, GeneralBoolChecker};
constexpr KV NUMERIAZER_NO_FORMAT{"RenamerKey/NUMERIAZER_NO_FORMAT", //
                                  Var{" %1\n"                        //
                                      " - %1\n"                      //
                                      // insert new items before me
                                      " (%1)"},                          //
                                  GeneralDataType::Type::MULTI_LINE_STR, //
                                  GeneralBoolChecker};
constexpr KV NUMERIAZER_NO_FORMAT_DEFAULT_INDEX{"RenamerKey/NUMERIAZER_NO_FORMAT_DEFAULT_INDEX", Var{0}, GeneralDataType::Type::PLAIN_INT, GeneralIntChecker};

constexpr KV MIN_WORDS_COUNT_IN_A_NAME{"RenamerKey/MIN_WORDS_COUNT_IN_A_NAME", Var{1}, GeneralDataType::Type::RANGE_INT, GeneralIntRangeChecker<0, 10>};
constexpr KV MAX_WORDS_COUNT_IN_A_NAME{"RenamerKey/MAX_WORDS_COUNT_IN_A_NAME", Var{3}, GeneralDataType::Type::RANGE_INT, GeneralIntRangeChecker<0, 10>};

constexpr KV FULL_PATH_END_LENGTH{"RenamerKey/FULL_PATH_END_LENGTH", Var{240}, GeneralDataType::Type::RANGE_INT, GeneralIntRangeChecker<0, 255>};

constexpr KV OPEN_SOURCE_ON_DOUBLE_CLICK_SW{"RenamerKey/OPEN_SOURCE_ON_DOUBLE_CLICK_SW", Var{false}, GeneralDataType::Type::PLAIN_BOOL, GeneralBoolChecker};

constexpr KV NAME_CASE_CHECKED_INDEX{"RenamerKey/NAME_CASE_CHECKED_INDEX", Var{-1}, GeneralDataType::Type::RANGE_INT, GeneralIntRangeChecker<-1, 16>};
constexpr KV NAME_CASE_LOWER_CASE_FILE_EXTENSION{"RenamerKey/NAME_CASE_LOWER_CASE_FILE_EXTENSION", Var{true}, GeneralDataType::Type::PLAIN_BOOL, GeneralBoolChecker};
} // namespace RenamerKey

#endif // RENAMERKEY_H
