#include "StyleSheetEditDelegate.h"
#include "Logger.h"
#include "GeneralDataType.h"
#include "NotificatorMacro.h"
#include "LineCheckerDisplayEffectHelper.h"
#include "PublicCheckMacro.h"
#include "NotificatorMacro.h"
#include "ComboBoxGeneral.h"
#include "LineEditGeneral.h"
#include "LineEditChecker.h"
#include "PlainTextEditGeneral.h"
#include "CastManager.h"
#include "StudiosManager.h"

#include <QPlainTextEdit>
#include <QLineEdit>
#include <QAction>
#include <QColor>
#include <QColorDialog>
#include <QFileDialog>
#include <QPainter>

StyleSheetEditDelegate::StyleSheetEditDelegate(int dataTypeRole, std::initializer_list<int> editableColumns, QObject *parent)
  : QStyledItemDelegate(parent)
  , mDataTypeRole{dataTypeRole}
  , mEditableColumns{editableColumns} {}

QWidget *StyleSheetEditDelegate::createEditor(QWidget *parent, const QStyleOptionViewItem &option, const QModelIndex &index) const {
  if (!mEditableColumns.contains(index.column())) {
    return QStyledItemDelegate::createEditor(parent, option, index);
  }
  const int dataType = index.data(mDataTypeRole).toInt();

  if (GeneralDataType::isComboBoxNeededInEditor(dataType)) {
    return ComboBoxGeneral::create(dataType, parent);
  }
  if (GeneralDataType::isLineEditWithCheckerNeededInEditor(dataType)) {
    return LineEditChecker::create(dataType, parent);
  }
  if (GeneralDataType::isLineEditWithActionNeededInEditor(dataType)) {
    return LineEditGeneral::create(dataType, parent);
  }
  if (GeneralDataType::isPlainTextEditNeededInEditor(dataType)) {
    return PlainTextEditGeneral::create(dataType, parent);
  }

  return QStyledItemDelegate::createEditor(parent, option, index);
}

void StyleSheetEditDelegate::initStyleOption(QStyleOptionViewItem *option, const QModelIndex &index) const {
  QStyledItemDelegate::initStyleOption(option, index);
  if (!mEditableColumns.contains(index.column())) {
    return;
  }
  const int dataType = index.data(mDataTypeRole).toInt();
  const QVariant displayRoleData = index.data(Qt::DisplayRole);
  if (GeneralDataType::isComboBoxNeededInEditor(dataType)) {
    option->text = ComboBoxGeneral::displayText(dataType, displayRoleData);
    return;
  }
}

void StyleSheetEditDelegate::paint(QPainter* painter, const QStyleOptionViewItem& option, const QModelIndex& index) const {
  CHECK_NULLPTR_RETURN_VOID(painter);
  // 1. plot basic image and text
  if (!mEditableColumns.contains(index.column())) {
    QStyledItemDelegate::paint(painter, option, index);
    return;
  }

  const int dataType = index.data(mDataTypeRole).toInt();
  if (dataType == GeneralDataType::Type::LINE_EDIT_VENDOR_CHECKER) {
    QStyleOptionViewItem opt = option;
    initStyleOption(&opt, index);
    const QString oneLineText = index.data(Qt::DisplayRole).toString();
    using namespace LineCheckerDisplayEffectHelper;
    if (!paintLineEditWithChecker(*painter, std::move(opt), oneLineText, StudiosManager::getInst().ProStudioMap().stdNameSet)) {
      QStyledItemDelegate::paint(painter, option, index);
    }
    return;
  }

  if (dataType == GeneralDataType::Type::COMMA_SEPERATED_STR_LIST_CAST_CHECKER) {
    QStyleOptionViewItem opt = option;
    initStyleOption(&opt, index);
    const QString textLF = index.data(Qt::DisplayRole).toString();
    using namespace LineCheckerDisplayEffectHelper;
    if (!paintPlainTextEditWithChecker(*painter, std::move(opt), textLF, CastManager::getInst().CastSet())) {
      QStyledItemDelegate::paint(painter, option, index);
    }
    return;
  }

  QStyledItemDelegate::paint(painter, option, index);
}

// 从模型中获取指定索引（index）的数据，并将其设置到编辑器中，以便用户可以看到当前值并进行编辑。
void StyleSheetEditDelegate::setEditorData(QWidget *editor, const QModelIndex &index) const {
  if (!mEditableColumns.contains(index.column())) {
    QStyledItemDelegate::setEditorData(editor, index);
    return;
  }
  const int dataType = index.data(mDataTypeRole).toInt();
  if (GeneralDataType::isComboBoxNeededInEditor(dataType)) {
    ComboBoxGeneral *comboBox = dynamic_cast<ComboBoxGeneral *>(editor);
    if (!comboBox) {
      LOG_E("Editor is not a GeneralComboBox for dataType[%d]", dataType);
      return;
    }
    QVariant editRoleData = index.model()->data(index, Qt::EditRole);
    comboBox->updateCurrentTextFromEditRole(editRoleData);
    return;
  }
  if (GeneralDataType::isPlainTextEditNeededInEditor(dataType)) {
    PlainTextEditGeneral *plainTextEdit = dynamic_cast<PlainTextEditGeneral *>(editor);
    if (!plainTextEdit) {
      LOG_E("Editor is not a QPlainTextEdit for dataType[%d]", dataType);
      return;
    }
    QVariant editRoleData = index.model()->data(index, Qt::EditRole);
    plainTextEdit->updateCurrentTextFromEditRole(editRoleData);
    return;
  }
  QStyledItemDelegate::setEditorData(editor, index);
}

void StyleSheetEditDelegate::setModelData(QWidget *editor, QAbstractItemModel *model, const QModelIndex &index) const {
  if (!mEditableColumns.contains(index.column())) {
    QStyledItemDelegate::setModelData(editor, model, index);
    return;
  }
  const int dataType = index.data(mDataTypeRole).toInt();
  if (GeneralDataType::isComboBoxNeededInEditor(dataType)) {
    const ComboBoxGeneral *comboBox = dynamic_cast<const ComboBoxGeneral *>(editor);
    if (!comboBox) {
      LOG_E("Editor is not a GeneralComboBox for dataType[%d]", dataType);
      return;
    }
    QVariant editRoleValue = comboBox->getSetDataEditRoleValue();
    bool setResult = model->setData(index, editRoleValue, Qt::EditRole);
    LOG_OE_P(setResult, "setModelData", "dataType[%d], index[(%d, %d)]", dataType, index.row(), index.column());
    return;
  }
  if (GeneralDataType::isLineEditWithActionNeededInEditor(dataType)) {
    LineEditGeneral *lineEdit = dynamic_cast<LineEditGeneral *>(editor);
    if (!lineEdit) {
      LOG_E("Editor is not a LineEditGeneral for dataType[%d]", dataType);
      return;
    }
    const QVariant editRoleValue = lineEdit->getSetDataEditRoleValue();
    bool setResult = model->setData(index, editRoleValue, Qt::EditRole);
    LOG_OE_P(setResult, "setModelData", "dataType[%d], index[(%d, %d)]", dataType, index.row(), index.column());
    return;
  }
  if (GeneralDataType::isPlainTextEditNeededInEditor(dataType)) {
    PlainTextEditGeneral *plainTextEdit = dynamic_cast<PlainTextEditGeneral *>(editor);
    if (!plainTextEdit) {
      LOG_E("Editor is not a QPlainTextEdit for dataType[%d]", dataType);
      return;
    }
    const QString editRoleValue = plainTextEdit->getSetDataEditRoleValue();
    model->setData(index, editRoleValue, Qt::EditRole); // no need checking here
    return;
  }
  QStyledItemDelegate::setModelData(editor, model, index);
}

void StyleSheetEditDelegate::updateEditorGeometry(QWidget *editor, const QStyleOptionViewItem &option, const QModelIndex &index) const {
  CHECK_NULLPTR_RETURN_VOID(editor);
  editor->setGeometry(option.rect);
}
