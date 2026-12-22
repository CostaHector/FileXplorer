#ifndef ITEMSPILECATEGORY_H
#define ITEMSPILECATEGORY_H
#include <QString>
#include <QRegularExpression>

namespace ItemsPileCategory {
const QRegularExpression IMG_PILE_NAME_PATTERN_STRICT{"^(.*?)( | - )(\\d{1,3})$"};
const QRegularExpression IMG_PILE_NAME_PATTERN{"^(.*?)( | - )(\\d{1,3})( \\d{1,4}x\\d{1,4})?$"};
const QRegularExpression IMG_PILE_NO_CORE_NAME_PATTERN{"^( | - )(\\d{1,3})( \\d{1,4}x\\d{1,4})?$"};

int GetImageNoTimeStampPatternLength(const QString& srcFrameImgBaseName);
}  // namespace ItemsPileCategory

#endif  // ITEMSPILECATEGORY_H
