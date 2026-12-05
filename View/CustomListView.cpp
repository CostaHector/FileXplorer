#include "CustomListView.h"

#include "Configuration.h"
#include "ImageTool.h"
#include "NotificatorMacro.h"
#include "ViewHelper.h"
#include "PublicCheckMacro.h"
#include "Bool2QtEnum.h"
#include "ViewSelectionHelper.h"

#include <QActionGroup>
#include <QContextMenuEvent>

QSet<QString> CustomListView::mListInstSet;

CustomListView::CustomListView(const QString& instName, QWidget* parent)  //
    : QListView{parent}, m_name{instName} {
  if (isNameExists(GetName())) {
    LOG_W("Instance list name[%s] already exist, memory key will override", qPrintable(GetName()));
  }
  mListInstSet.insert(GetName());

  setAlternatingRowColors(true);

  setSelectionBehavior(QAbstractItemView::SelectionBehavior::SelectRows);
  setSelectionMode(QAbstractItemView::SelectionMode::ExtendedSelection);

  setDragDropMode(QAbstractItemView::NoDragDrop);

  {
    const QString iconSizeMenuName{GetName() + " " + CustomListView::tr("Icon size")};
    _ICON_SIZE_MENU = new (std::nothrow) IconSizeMenu{iconSizeMenuName, GetName(), this};

    const QString textElideModeMenuName{GetName() + " " + CustomListView::tr("Text elide mode")};
    _TEXT_ELIDE_MODE_MENU = new (std::nothrow) TextElideModeMenu{textElideModeMenuName, GetName(), this};
  }

  {
    _FLOW_ORIENTATION_LTR = new (std::nothrow) QAction{QIcon{":img/ALIGN_HORIZONTAL_LEFT"}, CustomListView::tr("Flow Orientation: Left2Right"), this};
    CHECK_FALSE_RETURN_VOID(_FLOW_ORIENTATION_LTR);
    _FLOW_ORIENTATION_LTR->setCheckable(true);
    _FLOW_ORIENTATION_LTR->setToolTip("The items layout should flow LeftToRight if enabled, other Top2Bottom(by default)");

    _VIEW_MODE_LIST_ICON = new (std::nothrow) QAction{QIcon{":img/VIEW_MODE_ICON"}, CustomListView::tr("View Mode: Icon"), this};
    CHECK_NULLPTR_RETURN_VOID(_VIEW_MODE_LIST_ICON);
    _VIEW_MODE_LIST_ICON->setCheckable(true);
    _VIEW_MODE_LIST_ICON->setToolTip("Icon if enabled, other List(by default)");

    _RESIZED_MODE_ADJUST = new (std::nothrow) QAction{QIcon{":img/RESIZE_MODE_FIXED"}, CustomListView::tr("Resize Mode: Adjust"), this};
    CHECK_NULLPTR_RETURN_VOID(_RESIZED_MODE_ADJUST);
    _RESIZED_MODE_ADJUST->setCheckable(true);
    _RESIZED_MODE_ADJUST->setToolTip("The items will be laid out again when the view is resized if enabled, otherwise fixed. by default: adjust");

    _UNIFORM_ITEM_SIZES = new (std::nothrow) QAction{QIcon{":img/UNIFORM_ITEM_SIZES"}, CustomListView::tr("Uniform items sizes"), this};
    CHECK_NULLPTR_RETURN_VOID(_UNIFORM_ITEM_SIZES);
    _UNIFORM_ITEM_SIZES->setCheckable(true);
    _UNIFORM_ITEM_SIZES->setToolTip("all items in the listview have the same size, by default: false");

    _WRAPPING_ACTIONS = new (std::nothrow) QAction{QIcon{":img/LIST_WRAPPING"}, CustomListView::tr("Wrapping"), this};
    CHECK_NULLPTR_RETURN_VOID(_WRAPPING_ACTIONS);
    _WRAPPING_ACTIONS->setCheckable(true);
    _WRAPPING_ACTIONS->setToolTip("The layout should wrap when there is no more space in the visible area if enabled, by default: no wrap false");

    _THUMBNAIL_AS_DECORATION = new (std::nothrow) QAction{QIcon{":img/THUMBNAIL_FOR_FOLDER"}, CustomListView::tr("Use thumbnail as decoration"), this};
    CHECK_NULLPTR_RETURN_VOID(_THUMBNAIL_AS_DECORATION);
    _THUMBNAIL_AS_DECORATION->setCheckable(true);
    _THUMBNAIL_AS_DECORATION->setChecked(false);
  }

  m_menu = new (std::nothrow) AddableMenu{GetName() + "_menu", this};
  CHECK_NULLPTR_RETURN_VOID(m_menu);
  m_menu->setToolTipsVisible(true);
  AddItselfAction2Menu();

  SubscribePublicActions();
}

void CustomListView::SubscribePublicActions() {
  connect(_ICON_SIZE_MENU, &IconSizeMenu::iconScaledIndexChanged, this, &CustomListView::onIconScaledIndexChanged);
  connect(_ICON_SIZE_MENU, &IconSizeMenu::iconVerticalLongerModeChanged, this, &CustomListView::onIconVerticalLongerModeChanged);
  connect(_TEXT_ELIDE_MODE_MENU, &TextElideModeMenu::reqTextElideModeChanged, this, &QListView::setTextElideMode);

  connect(_FLOW_ORIENTATION_LTR, &QAction::toggled, this, &CustomListView::onFlowOrientationChanged);
  connect(_VIEW_MODE_LIST_ICON, &QAction::toggled, this, &CustomListView::onViewModeListIconToggled);
  connect(_RESIZED_MODE_ADJUST, &QAction::toggled, this, &CustomListView::onResizeModeToggled);
  connect(_WRAPPING_ACTIONS, &QAction::toggled, this, &CustomListView::onWrapingToggled);
  connect(_UNIFORM_ITEM_SIZES, &QAction::toggled, this, &CustomListView::onUniformItemSizedToggled);

  connect(_THUMBNAIL_AS_DECORATION, &QAction::toggled, this, &CustomListView::onUseThumbnailAsDecorationRoleChanged);
}

CustomListView::~CustomListView() {
  Configuration().setValue(GetName() + "/FLOW_ORIENTATION", QtEnum2Bool::fromFlow(flow()));
  Configuration().setValue(GetName() + "/VIEW_MODE_LIST_ICON", QtEnum2Bool::fromViewMode(viewMode()));
  Configuration().setValue(GetName() + "/RESIZED_MODE_FIXED_OR_ADJUST", QtEnum2Bool::fromResizeMode(resizeMode()));
  Configuration().setValue(GetName() + "/WRAPPING_ACTIONS", isWrapping());
  Configuration().setValue(GetName() + "/UNIFORM_ITEM_SIZES", uniformItemSizes());
}

void CustomListView::contextMenuEvent(QContextMenuEvent* event) {
  CHECK_NULLPTR_RETURN_VOID(event);
  if (m_menu != nullptr) {
#ifndef RUNNING_UNIT_TESTS
    m_menu->popup(viewport()->mapToGlobal(event->pos()));  // or QCursor::pos()
#endif
    event->accept();
    return;
  }
  QListView::contextMenuEvent(event);
}

void CustomListView::wheelEvent(QWheelEvent* event) {
  if (event->modifiers() == Qt::ControlModifier) {
    QPoint numDegrees = event->angleDelta() / 8;
    if (!numDegrees.isNull()) {
      int numSteps = numDegrees.y() / 15;
      const int oldScaledIndex = _ICON_SIZE_MENU->GetScaledIndex();
      if (!_ICON_SIZE_MENU->UpdateScaledIndexInWheelEvent(oldScaledIndex + (numSteps > 0 ? 1 : -1))) {
        return;
      }
      onIconScaledIndexChanged(_ICON_SIZE_MENU->GetScaledIndex());
      event->accept();
      return;
    }
  }
  QListView::wheelEvent(event);
}

void CustomListView::onIconScaledIndexChanged(int newScaledIndex) {
  const QSize newIconSize = IMAGE_SIZE::CandidateSize(newScaledIndex, _ICON_SIZE_MENU->isVerticalLongerMode());
  setIconSize(newIconSize); // emit iconSizeChanged(newIconSize) automatically just like slot toggle() of Checkable QAction
  LOG_OK_P("[Change] Icon size", "%dx%d", newIconSize.width(), newIconSize.height());
}

void CustomListView::onIconVerticalLongerModeChanged(bool bIconVerticalLongerMode) {
  const QSize newIconSize = IMAGE_SIZE::CandidateSize(_ICON_SIZE_MENU->GetScaledIndex(), bIconVerticalLongerMode);
  setIconSize(newIconSize);
  LOG_OK_P("[Change] Icon vertical longer mode changed", "bool:%d, %dx%d", bIconVerticalLongerMode, newIconSize.width(), newIconSize.height());
}

void CustomListView::PushFrontExclusiveActions(const QList<QAction*>& acts) {
  CHECK_NULLPTR_RETURN_VOID(m_menu);
  m_menu->push_front(acts);
}

void CustomListView::PushBackExclusiveActions(const QList<QAction*>& acts) {
  CHECK_NULLPTR_RETURN_VOID(m_menu);
  m_menu->push_back(acts);
}

void CustomListView::AddItselfAction2Menu() {
  m_menu->addSeparator();
  m_menu->addMenu(_ICON_SIZE_MENU);
  m_menu->addMenu(_TEXT_ELIDE_MODE_MENU);
  m_menu->addAction(_FLOW_ORIENTATION_LTR);
  m_menu->addAction(_VIEW_MODE_LIST_ICON);
  m_menu->addAction(_RESIZED_MODE_ADJUST);
  m_menu->addAction(_WRAPPING_ACTIONS);
  m_menu->addAction(_UNIFORM_ITEM_SIZES);
  m_menu->addAction(_THUMBNAIL_AS_DECORATION);
}

void CustomListView::onFlowOrientationChanged(const bool bLeft2Right) {
  setFlow(Bool2QtEnum::toFlow(bLeft2Right));
}
void CustomListView::onViewModeListIconToggled(const bool bIconMode) {
  setViewMode(Bool2QtEnum::toViewMode(bIconMode));
}
void CustomListView::onResizeModeToggled(const bool bAdjust) {
  setResizeMode(Bool2QtEnum::toResizeMode(bAdjust));
}
void CustomListView::onWrapingToggled(const bool bWapping) {
  setWrapping(bWapping);
}
void CustomListView::onUniformItemSizedToggled(const bool bUniform) {
  setUniformItemSizes(bUniform);
}

void CustomListView::InitListView() {
  initExclusivePreferenceSetting();
  setEditTriggers(m_defaultEditTrigger);

  // top2bottom, list
  _FLOW_ORIENTATION_LTR->setChecked(Configuration().value(GetName() + "/FLOW_ORIENTATION", m_defaultFlowLeft2Right).toBool());
  _VIEW_MODE_LIST_ICON->setChecked(Configuration().value(GetName() + "/VIEW_MODE_LIST_ICON", m_defaultViewModeIcon).toBool());
  _RESIZED_MODE_ADJUST->setChecked(Configuration().value(GetName() + "/RESIZED_MODE_FIXED_OR_ADJUST", m_resizeModeAdjustFixed).toBool());
  _WRAPPING_ACTIONS->setChecked(Configuration().value(GetName() + "/WRAPPING_ACTIONS", m_defaultWrapping).toBool());
  _UNIFORM_ITEM_SIZES->setChecked(Configuration().value(GetName() + "/UNIFORM_ITEM_SIZES", m_uniformItemSize).toBool());

  const int sizeScaledIndex = _ICON_SIZE_MENU->GetScaledIndex();
  const bool bIconVerticalLongerMode = _ICON_SIZE_MENU->isVerticalLongerMode();
  const QSize iconSz = IMAGE_SIZE::CandidateSize(sizeScaledIndex, bIconVerticalLongerMode);
  setIconSize(iconSz);
  // setGridSize(iconSz);
  setTextElideMode(_TEXT_ELIDE_MODE_MENU->GetTextElideMode());

  onFlowOrientationChanged(_FLOW_ORIENTATION_LTR->isChecked());
  onViewModeListIconToggled(_VIEW_MODE_LIST_ICON->isChecked());
  onResizeModeToggled(_RESIZED_MODE_ADJUST->isChecked());
  onWrapingToggled(_WRAPPING_ACTIONS->isChecked());
  onUniformItemSizedToggled(_UNIFORM_ITEM_SIZES->isChecked());
}

void CustomListView::mousePressEvent(QMouseEvent* event) {
  CHECK_NULLPTR_RETURN_VOID(event)
  if (ViewHelper::onMouseSidekeyBackwardForward(event->modifiers(), event->button())) {
    event->accept();
    return;
  }
  QListView::mousePressEvent(event);
}

QModelIndexList CustomListView::selectedRowsSource() const {
  return ViewSelectionHelper::selectedRowsSourceCore(*this);
}

QModelIndex CustomListView::currentIndexSource() const {
  return ViewSelectionHelper::currentIndexSourceCore(*this);
}