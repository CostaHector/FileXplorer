#ifndef RENAMEHELPER_H
#define RENAMEHELPER_H

#include <QStringList>
namespace RenameHelper {
QString RmvBelongLetter(const QString& word);
bool IsNameWordChar(QChar ch);

QStringList SpecialDigitReplace2Char(const QStringList& replaceeList);
QStringList ReplaceRename(const QStringList& replaceeList, const QString& oldString, const QString& newString, bool bCaseSensitive);
QStringList ReplaceRename(const QStringList& replaceeList, const QRegularExpression& repRegex, const QString& newString);
QStringList NumerizeRename(const QStringList& replaceeList, const QStringList& suffixs, const QString& baseName, const int startInd, const QString& namePattern, bool bCounterExtByExt = true);
QStringList InsertRename(const QStringList& replaceeList, const QString& insertString, const int insertAt);
QStringList PrependParentFolderNameToFileName(const QStringList& parentFolders, const QStringList& completeNames, const QStringList& suffixs);
QStringList ReplaceSecondaryNameByPrimaryName(const QStringList& replaceeList, int minWords, int maxWords, const QHash<QString, QString>& secondary2primary);

int GetDigitsCount(int number);
QString GetNameWithPatternIndex(const QString& baseName, const QString& namePattern, int index, int fieldWidth);
}

#endif  // RENAMEHELPER_H
