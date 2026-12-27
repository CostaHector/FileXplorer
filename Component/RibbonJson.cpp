#include "RibbonJson.h"
#include "PublicCheckMacro.h"
#include "ImageTool.h"
#include "StyleSheet.h"
#include "JsonActions.h"
#include "ViewActions.h"
#include "JsonOpMemoryKey.h"


RibbonJson::RibbonJson(const QString& title, QWidget* parent) //
  : QToolBar{title, parent}                                   //
{
  auto& inst = JsonActions::GetInst();

  mSyncCacheFileSystemTb = new (std::nothrow) QToolBar{"Sync cache/file system", this};
  CHECK_NULLPTR_RETURN_VOID(mSyncCacheFileSystemTb);
  mSyncCacheFileSystemTb->addAction(inst._RELOAD_JSON_FROM_FROM_DISK);
  mSyncCacheFileSystemTb->addAction(inst._SYNC_NAME_FIELD_FROM_FILENAME);
  mSyncCacheFileSystemTb->addAction(inst._EXPORT_CAST_STUDIO_TO_DICTION);
  mSyncCacheFileSystemTb->setToolButtonStyle(Qt::ToolButtonStyle::ToolButtonTextBesideIcon);
  mSyncCacheFileSystemTb->setOrientation(Qt::Orientation::Vertical);
  mSyncCacheFileSystemTb->setIconSize(QSize(IMAGE_SIZE::TABS_ICON_IN_MENU_16, IMAGE_SIZE::TABS_ICON_IN_MENU_16));
  SetLayoutAlightment(mSyncCacheFileSystemTb->layout(), Qt::AlignmentFlag::AlignLeft);

  mFieldCaseOperTb = new (std::nothrow) QToolBar{"Field case Control", this};
  CHECK_NULLPTR_RETURN_VOID(mFieldCaseOperTb);
  mFieldCaseOperTb->addAction(inst._CAPITALIZE_FIRST_LETTER_IN_SELECTION);
  mFieldCaseOperTb->addAction(inst._LOWER_ALL_LETTERS_IN_SELECTION);
  mFieldCaseOperTb->addAction(inst._SET_CONTENTS_UNFIXED);
  mFieldCaseOperTb->setToolButtonStyle(Qt::ToolButtonStyle::ToolButtonTextBesideIcon);
  mFieldCaseOperTb->setOrientation(Qt::Orientation::Vertical);
  mFieldCaseOperTb->setIconSize(QSize(IMAGE_SIZE::TABS_ICON_IN_MENU_16, IMAGE_SIZE::TABS_ICON_IN_MENU_16));
  SetLayoutAlightment(mFieldCaseOperTb->layout(), Qt::AlignmentFlag::AlignLeft);

  mInitFormatStudioCastField = new (std::nothrow) QToolBar{"Init/Hint/Format studio/cast", this};
  CHECK_NULLPTR_RETURN_VOID(mInitFormatStudioCastField);
  mInitFormatStudioCastField->addAction(inst._INIT_STUDIO_CAST_FIELD);
  mInitFormatStudioCastField->addAction(inst._SORT_DEDUP_CAST);
  mInitFormatStudioCastField->addAction(inst._SET_CONTENTS_FIXED);
  mInitFormatStudioCastField->setToolButtonStyle(Qt::ToolButtonStyle::ToolButtonTextBesideIcon);
  mInitFormatStudioCastField->setOrientation(Qt::Orientation::Vertical);
  mInitFormatStudioCastField->setIconSize(QSize(IMAGE_SIZE::TABS_ICON_IN_MENU_16, IMAGE_SIZE::TABS_ICON_IN_MENU_16));
  SetLayoutAlightment(mInitFormatStudioCastField->layout(), Qt::AlignmentFlag::AlignLeft);

  mInferNameTb = new (std::nothrow) QToolBar{"Hint/Sync Names", this};
  CHECK_NULLPTR_RETURN_VOID(mInferNameTb);
  mInferNameTb->addAction(inst._COMPOSE_NAME_WITH_CAST);
  mInferNameTb->addAction(inst._SYNC_FILE_NAMES_WITH_NAME_CAST);
  mInferNameTb->setToolButtonStyle(Qt::ToolButtonStyle::ToolButtonTextBesideIcon);
  mInferNameTb->setOrientation(Qt::Orientation::Vertical);
  mInferNameTb->setIconSize(QSize(IMAGE_SIZE::TABS_ICON_IN_MENU_24, IMAGE_SIZE::TABS_ICON_IN_MENU_24));
  SetLayoutAlightment(mInferNameTb->layout(), Qt::AlignmentFlag::AlignLeft);

  mInferStudioCastFromSelection = new (std::nothrow) QToolBar{"Infer studio/cast", this};
  CHECK_NULLPTR_RETURN_VOID(mInferStudioCastFromSelection);
  mInferStudioCastFromSelection->addAction(inst._EXTRACT_CAST_STUDIO );
  mInferStudioCastFromSelection->addAction(inst._INFER_CAST_FROM_SELECTION);
  mInferStudioCastFromSelection->addAction(inst._INFER_CAST_FROM_UPPERCASE_SELECTION);
  mInferStudioCastFromSelection->setToolButtonStyle(Qt::ToolButtonStyle::ToolButtonTextBesideIcon);
  mInferStudioCastFromSelection->setOrientation(Qt::Orientation::Vertical);
  mInferStudioCastFromSelection->setIconSize(QSize(IMAGE_SIZE::TABS_ICON_IN_MENU_16, IMAGE_SIZE::TABS_ICON_IN_MENU_16));
  SetLayoutAlightment(mInferStudioCastFromSelection->layout(), Qt::AlignmentFlag::AlignLeft);

  mStudioMenu = new (std::nothrow) MenuToolButton{inst.m_studioOperationList,
                                                  QToolButton::ToolButtonPopupMode::MenuButtonPopup,
                                                  Qt::ToolButtonStyle::ToolButtonTextUnderIcon,
                                                  IMAGE_SIZE::TABS_ICON_IN_MENU_24,
                                                  this};
  mStudioMenu->SetCaption(QIcon(":img/STUDIO"), tr("Studio"), "Set/Clear studio");
  mStudioMenu->InitDefaultActionFromQSetting(JsonOpMemoryKey::STUDIO_OPERATION, true);

  mCastMenu = new (std::nothrow) MenuToolButton{inst.m_castOperationList,
                                                QToolButton::ToolButtonPopupMode::MenuButtonPopup,
                                                Qt::ToolButtonStyle::ToolButtonTextUnderIcon,
                                                IMAGE_SIZE::TABS_ICON_IN_MENU_48,
                                                this};
  mCastMenu->InitDefaultActionFromQSetting(JsonOpMemoryKey::CAST_OPERATION, true);

  mTagsMenu = new (std::nothrow) MenuToolButton{inst.m_tagsOperationList,
                                                QToolButton::ToolButtonPopupMode::MenuButtonPopup,
                                                Qt::ToolButtonStyle::ToolButtonTextUnderIcon,
                                                IMAGE_SIZE::TABS_ICON_IN_MENU_48,
                                                this};
  mTagsMenu->InitDefaultActionFromQSetting(JsonOpMemoryKey::TAGS_OPERATION, true);

  MenuToolButton* updateMd5Btn = new (std::nothrow) MenuToolButton{QList<QAction*>{inst._UPDATE_MD5_FIELD, inst._UPDATE_FULL_MD5_FIELD},
                                                                   QToolButton::ToolButtonPopupMode::MenuButtonPopup,
                                                                   Qt::ToolButtonStyle::ToolButtonTextBesideIcon,
                                                                   IMAGE_SIZE::TABS_ICON_IN_MENU_16,
                                                                   this};
  updateMd5Btn->InitDefaultActionFromQSetting(JsonOpMemoryKey::UPDATE_MD5_OPERATION, true);

  mUpdateFieldTb = new (std::nothrow) QToolBar{"Duration/Size/Hash field update", this};
  CHECK_NULLPTR_RETURN_VOID(mUpdateFieldTb);
  mUpdateFieldTb->addAction(inst._UPDATE_DURATION_FIELD);
  mUpdateFieldTb->addAction(inst._UPDATE_SIZE_FIELD);
  mUpdateFieldTb->addWidget(updateMd5Btn);
  mUpdateFieldTb->setToolButtonStyle(Qt::ToolButtonStyle::ToolButtonTextBesideIcon);
  mUpdateFieldTb->setOrientation(Qt::Orientation::Vertical);
  mUpdateFieldTb->setIconSize(QSize(IMAGE_SIZE::TABS_ICON_IN_MENU_16, IMAGE_SIZE::TABS_ICON_IN_MENU_16));
  SetLayoutAlightment(mUpdateFieldTb->layout(), Qt::AlignmentFlag::AlignLeft);

  addAction(ViewActions::GetInst()._JSON_VIEW);
  addSeparator();
  addAction(inst._SAVE_CURRENT_CHANGES);
  addSeparator();
  addWidget(mSyncCacheFileSystemTb);
  addSeparator();
  addWidget(mFieldCaseOperTb);
  addSeparator();
  addWidget(mInitFormatStudioCastField);
  addWidget(mInferNameTb);
  addWidget(mInferStudioCastFromSelection);
  addSeparator();
  addWidget(mStudioMenu);
  addWidget(mCastMenu);
  addWidget(mTagsMenu);
  addSeparator();
  addAction(inst._UPDATE_JSON_KEY_VALUE_PAIR);
  addWidget(mUpdateFieldTb);
  addSeparator();
  addAction(inst._CHECK_SAMPLEMD5_AND_VIDNAME_CONSISTENCY);

  setToolButtonStyle(Qt::ToolButtonStyle::ToolButtonTextUnderIcon);
}
