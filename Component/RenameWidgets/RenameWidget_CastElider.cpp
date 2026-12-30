#include "RenameWidget_CastElider.h"
#include "PublicCheckMacro.h"
#include "NameTool.h"
#include "Configuration.h"
#include "RenamerKey.h"

constexpr int RenameWidget_CastElider::JSON_BASENAME_LENGTH_MIN, RenameWidget_CastElider::JSON_BASENAME_LENGTH_MAX;

RenameWidget_CastElider::~RenameWidget_CastElider() {
  setConfig(RenamerKey::FULL_PATH_END_LENGTH, m_fullpathLengthEndValue);
}

void RenameWidget_CastElider::initDefaultSwitchSetting() {
  m_nameSeparateExtDefault = DefaultSwitchSetting{true, true, false, false};
  m_recursiveDefault = DefaultSwitchSetting{true, false, false, false};
}

void RenameWidget_CastElider::initExclusiveSetting() {
}

QToolBar* RenameWidget_CastElider::InitControlTB() {
  auto* elideSectionTb = new (std::nothrow) QToolBar{"Drop Control Toolbar", this};
  CHECK_NULLPTR_RETURN_NULLPTR(elideSectionTb);
  auto* pFullPathEndLengthLabel = new (std::nothrow) QLabel{tr("Full path length limit (excl.):"), elideSectionTb};
  CHECK_NULLPTR_RETURN_NULLPTR(pFullPathEndLengthLabel);

  elideSectionTb->addWidget(pFullPathEndLengthLabel);
  elideSectionTb->addWidget(m_fullpathEndLengthLE);
  elideSectionTb->addSeparator();
  elideSectionTb->addWidget(m_recursiveCB);
  elideSectionTb->addWidget(m_nameSeparateExtCB);
  return elideSectionTb;
}

void RenameWidget_CastElider::extraSubscribe() {
  connect(m_fullpathEndLengthLE, &QLineEdit::textEdited, this, &RenameWidget_CastElider::onFullPathEndLengthChanged);
}

void RenameWidget_CastElider::InitExtraMemberWidget() {
  m_fullpathLengthEndValue = getConfig(RenamerKey::FULL_PATH_END_LENGTH).toInt();
  m_fullpathEndLengthLE = new (std::nothrow) QLineEdit{QString::number(m_fullpathLengthEndValue), this};
  CHECK_NULLPTR_RETURN_VOID(m_fullpathEndLengthLE);
  m_fullpathEndLengthLE->setToolTip("Full path length upper bound (exclusive). The bound itself is not included.");
}

void RenameWidget_CastElider::InitExtraCommonVariable() {
  windowTitleFormat = QString("Cast Elider | %1 item(s) under [%2]");
  setWindowTitle(windowTitleFormat);
  setWindowIcon(QIcon(":/JsonEditor/FILENAME_FROM_JSON_NAME"));
}

bool RenameWidget_CastElider::onFullPathEndLengthChanged(const QString& maxNameLengthStr) {
  bool isnumeric = false;
  const int maxNameLength = maxNameLengthStr.toInt(&isnumeric);
  if (!isnumeric) {
    LOG_W("Insert index[%s] must be a number, unchange", qPrintable(maxNameLengthStr));
    return false;
  }

  if (RenamerKey::FULL_PATH_END_LENGTH.pChecker) {
    if (!RenamerKey::FULL_PATH_END_LENGTH.pChecker(maxNameLength)) {
      LOG_W("Insert index[%d] out of range", maxNameLength);
      return false;
    }
  }
  if (m_fullpathLengthEndValue == maxNameLength) {
    return false;
  }
  m_fullpathLengthEndValue = maxNameLength;
  OnlyTriggerRenameCore();
  return true;
}

QStringList RenameWidget_CastElider::RenameCore(const QStringList& replaceeList) const {
  decltype(m_relatedFile2Json)::const_iterator itFile2Json;
  decltype(m_relativeJson2CastList)::const_iterator itRelativeJson2Cast;

  QStringList newNames;
  newNames.reserve(replaceeList.size());
  for (int i = 0; i < replaceeList.size(); ++i) {
    // json相关文件的相对路径
    const QString& relativePath2relatedFile = relativePathAt(i);
    const QString& noLeadSlashRelativePath2relatedFile = relativePath2relatedFile.mid(1);

    itFile2Json = m_relatedFile2Json.find(noLeadSlashRelativePath2relatedFile);
    if (itFile2Json == m_relatedFile2Json.cend()) {
      newNames.push_back("");
      LOG_W("Related json file not found using related file key[%s]", qPrintable(noLeadSlashRelativePath2relatedFile));
      continue;
    }
    // json自身文件相对路径
    const QString& noLeadingSlashRelativeJsonFilePath = itFile2Json.value();
    const QString& relativeJsonFilePath = '/' + noLeadingSlashRelativeJsonFilePath;
    itRelativeJson2Cast = m_relativeJson2CastList.find(noLeadingSlashRelativeJsonFilePath);
    if (itRelativeJson2Cast == m_relativeJson2CastList.cend()) {
      newNames.push_back("");
      LOG_W("Cast list not found using relative json path key[%s]", qPrintable(noLeadingSlashRelativeJsonFilePath));
      continue;
    }
    const QStringList& castList = itRelativeJson2Cast.value();

    // /pre/                          =       pre
    // /pre/Marvel Films 2.jpg        =       relativePath2relatedFile
    // /pre/Marvel Films.json         =       relativeJsonFilePath
    // e.g."
    // relativePath2relatedFile = "/pre/Marvel Films 2.jpg":
    // newName:
    // [coreNameStartAt, coreNameEndAt)    +     castList            + [coreNameEndAt, end)
    // "Marvel Films"                      + " - cast 1, cast 2"     + " 2.jpg"
    // Marvel Films - cast 1, cast 2 2.jpg
    // Marvel Films - cast 1, cast.json
    const QString& pre = preAt(i);
    const int coreNameStartAt = pre.size();
    const int coreNameEndAt = relativeJsonFilePath.size() - (sizeof(".json") - 1);
    const QString& coreName = relativePath2relatedFile.mid(coreNameStartAt, coreNameEndAt - coreNameStartAt);

    // 计算预留字符数给Name和Cast拼接, 两种方式, 这里采用2
    // 1: 上限-前缀长度-后置后缀, 非item的前面都视为前缀, 从coreNameEndAt开始到均视为后置后缀, 此时会导致.json, .jpg省略不同导致无法分组, 影响Scene视图
    // 2: 上限-前缀长度-".json", 就可以分组到一起了
    const QString textAfterBase = relativePath2relatedFile.mid(coreNameEndAt).chopped(mExts[i].size());
    // const int charsCntLeftForCoreName = m_fullpathLengthEndValue - pathBeforeItemCharsCountAt(i) - relativePath2relatedFile.midRef(coreNameEndAt).size();
    const int charsCntLeftForCoreName = m_fullpathLengthEndValue - pathBeforeItemCharsCountAt(i) - (sizeof(".json") - 1);
    newNames.push_back(NameTool::ComposeNameWithinLimit(coreName, castList, charsCntLeftForCoreName) + textAfterBase);
  }
  return newNames;
}