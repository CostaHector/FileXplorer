#include "HorMenuInHeader.h"
#include "Configuration.h"
#include "PublicCheckMacro.h"
#include "ColumnVisibilityDialog.h"
#include "NotificatorMacro.h"

constexpr QChar HorMenuInHeader::SW_OFF;
constexpr QChar HorMenuInHeader::SW_ON;

const QString& HorMenuInHeader::DEFAULT_SWITCHES() {
  static const QString defSwitches(50, SW_ON);
  return defSwitches;
}

HorMenuInHeader::HorMenuInHeader(const QString& proName, QWidget* parent)
    : MenuInHeader{proName, Qt::Orientation::Horizontal, parent},
      m_columnVisibiltyKey{GetName() + "/COLUMN_VISIBILITY"},
      m_sortByColumnSwitchKey{GetName() + "/SORT_BY_COLUMN_SWITCH"},
      m_columnsShowSwitch{Configuration().value(m_columnVisibiltyKey, DEFAULT_SWITCHES()).toString()} {
  _COLUMNS_VISIBILITY = new (std::nothrow) QAction(QIcon{":/TopSideToolBar/COLUMN_VISIBILITY"}, tr("Column visibility"), this);
  _HIDE_THIS_COLUMN = new (std::nothrow) QAction(QIcon{":/TopSideToolBar/HIDE_THIS_COLUMN"}, tr("Hide this column"), this);

  _ENABLE_COLUMN_SORT = new (std::nothrow) QAction(QIcon{":/TopSideToolBar/SORTING_FILE_FOLDER"}, tr("Enable column sort"), this);
  _ENABLE_COLUMN_SORT->setCheckable(true);
  _ENABLE_COLUMN_SORT->setChecked(Configuration().value(m_sortByColumnSwitchKey, true).toBool());
  _ENABLE_COLUMN_SORT->setToolTip(QString("<b>%1 (%2)</b><br/> Enable/Disable sort by click on horizontal header")
                                      .arg(_ENABLE_COLUMN_SORT->text(), _ENABLE_COLUMN_SORT->shortcut().toString()));

  AddActionToMenu(nullptr);
  AddActionToMenu(_COLUMNS_VISIBILITY);
  AddActionToMenu(_HIDE_THIS_COLUMN);
  AddActionToMenu(nullptr);
  AddActionToMenu(_ENABLE_COLUMN_SORT);

  connect(_HIDE_THIS_COLUMN, &QAction::triggered, this, &HorMenuInHeader::onHideThisColumnTriggered);
  connect(_ENABLE_COLUMN_SORT, &QAction::toggled, this, &HorMenuInHeader::reqSortEnabled);
  connect(_COLUMNS_VISIBILITY, &QAction::triggered, this, &HorMenuInHeader::onColumnVisibilityAdjust);
}

HorMenuInHeader::~HorMenuInHeader() {
  Configuration().setValue(m_columnVisibiltyKey, m_columnsShowSwitch);
  Configuration().setValue(m_sortByColumnSwitchKey, _ENABLE_COLUMN_SORT->isChecked());
}

bool HorMenuInHeader::onHideThisColumnTriggered() {
  const int clickedSection = GetClickedSection();
  InvalidateClickedSection();
  if (!(0 <= clickedSection && clickedSection < m_columnsShowSwitch.size())) {
    LOG_WARN_P("[Skip] HideThisColumn", "Invalid column index[%d]", clickedSection);
    return false;
  }
  if (isColumnHidden(clickedSection)) {
    LOG_INFO_P("[Skip] Column already hide", "Select another column[not col %d] to hide", clickedSection);
    return false;
  }
  m_columnsShowSwitch[clickedSection] = SW_OFF;
  emit reqHideAColumn(clickedSection, true);  // tableview call setColumnHidden(clickedSection, true);
  return true;
}

bool HorMenuInHeader::onColumnVisibilityAdjust() {
  auto* model_ = this->model();
  CHECK_NULLPTR_RETURN_FALSE(model_)

  const int tableColumnsCount{count()};
  QString tempSwitches;
  if (tableColumnsCount < m_columnsShowSwitch.size()) {
    tempSwitches = m_columnsShowSwitch.left(tableColumnsCount);
  } else {
    tempSwitches += m_columnsShowSwitch;
    tempSwitches += QString{tableColumnsCount - m_columnsShowSwitch.size(), SW_ON};
  }
  if (tempSwitches.size() != tableColumnsCount) {
    LOG_W("switches count[%d] should equal to column cnt[%d]", tempSwitches.size(), tableColumnsCount);
    return false;
  }

  // get column title(s)
  bool bAccepted{false};
  QString newSwitches;
  std::tie(newSwitches, bAccepted) = ColumnVisibilityDialog::GetSwitches(getTitles(), tempSwitches, GetName(), this);
  if (!bAccepted) {
    return false;
  }
  m_columnsShowSwitch.swap(newSwitches);

  emit reqUpdateColumnVisibilty();
  return true;
}

void HorMenuInHeader::onShowAllColumns() {
  m_columnsShowSwitch.replace(SW_OFF, SW_ON);
  emit reqUpdateColumnVisibilty();
}

const QStringList& HorMenuInHeader::getTitles() const {  //
  if (m_horHeaderTitles.isEmpty()) {
    if (const QAbstractItemModel* pModel = model()) {
      QStringList titlesTempList;
      const int columnCount = pModel->columnCount();
      for (int col = 0; col < columnCount; ++col) {
        const QString& headTitle = pModel->headerData(col, Qt::Orientation::Horizontal, Qt::DisplayRole).toString();
        titlesTempList.push_back(headTitle);
      }
      InitHorHeaderTitles(titlesTempList);
    }
  }
  return m_horHeaderTitles;
}

void HorMenuInHeader::InitHorHeaderTitles(QStringList& newTitles) const {
  m_horHeaderTitles.swap(newTitles);
}
