#include "ldf_table_widget.h"
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QComboBox>
#include <QStyledItemDelegate>

namespace lu_widgets {

// Values use control characters as list delimiters (U+001D, U+001F). They are shown as the
// matching "control picture" (U+2400 and up), so they can be seen, kept and typed in an edit.
static QString to_cell(const std::string& s) {
    QString qs = QString::fromStdString(s);
    for (QChar& c : qs) {
        if (c.unicode() < 0x20) c = QChar(0x2400 + c.unicode());
    }
    return qs;
}

static std::string from_cell(QString qs) {
    for (QChar& c : qs) {
        if (c.unicode() >= 0x2400 && c.unicode() < 0x2420) c = QChar(c.unicode() - 0x2400);
    }
    return qs.toStdString();
}

struct LdfTypeInfo {
    uint8_t id;
    const char* name;
};

static constexpr LdfTypeInfo LDF_TYPES[] = {
    {0,  "WString"},
    {1,  "S32"},
    {3,  "Float"},
    {4,  "Double"},
    {5,  "U32"},
    {7,  "Bool"},
    {8,  "U64"},
    {9,  "ObjId"},
    {13, "Utf8"},
};

static constexpr int LDF_TYPE_COUNT = sizeof(LDF_TYPES) / sizeof(LDF_TYPES[0]);

static QString ldf_type_display(int type) {
    for (int i = 0; i < LDF_TYPE_COUNT; ++i) {
        if (LDF_TYPES[i].id == type)
            return QString("%1 (%2)").arg(LDF_TYPES[i].name).arg(type);
    }
    if (type == -1) return "None (-1)";  // the entry has no "type:" part
    return QString("Unknown (%1)").arg(type);
}

// The number in "Name (number)".
static int ldf_type_from_display(const QString& text) {
    return text.mid(text.lastIndexOf('(') + 1).chopped(1).toInt();
}

class LdfTypeDelegate : public QStyledItemDelegate {
public:
    using QStyledItemDelegate::QStyledItemDelegate;

    QWidget* createEditor(QWidget* parent, const QStyleOptionViewItem&,
                          const QModelIndex&) const override {
        auto* combo = new QComboBox(parent);
        for (int i = 0; i < LDF_TYPE_COUNT; ++i) {
            combo->addItem(QString("%1 (%2)").arg(LDF_TYPES[i].name).arg(LDF_TYPES[i].id),
                           LDF_TYPES[i].id);
        }
        return combo;
    }

    void setEditorData(QWidget* editor, const QModelIndex& index) const override {
        auto* combo = static_cast<QComboBox*>(editor);
        QString text = index.data().toString();
        for (int i = 0; i < combo->count(); ++i) {
            if (combo->itemText(i) == text) {
                combo->setCurrentIndex(i);
                return;
            }
        }
        // A type not in the list: offer it too, so that opening the editor does not change it.
        combo->addItem(text);
        combo->setCurrentIndex(combo->count() - 1);
    }

    void setModelData(QWidget* editor, QAbstractItemModel* model,
                      const QModelIndex& index) const override {
        auto* combo = static_cast<QComboBox*>(editor);
        model->setData(index, combo->currentText());
    }
};

LdfTableWidget::LdfTableWidget(QWidget* parent) : QWidget(parent) {
    auto* layout = new QVBoxLayout(this);
    layout->setContentsMargins(0, 0, 0, 0);

    table_ = new QTableWidget;
    table_->setColumnCount(3);
    table_->setHorizontalHeaderLabels({"Key", "Type", "Value"});
    table_->horizontalHeader()->setStretchLastSection(true);
    table_->setEditTriggers(QAbstractItemView::DoubleClicked | QAbstractItemView::EditKeyPressed);
    table_->setItemDelegateForColumn(1, new LdfTypeDelegate(table_));
    layout->addWidget(table_);

    auto* btn_layout = new QHBoxLayout;
    btn_layout->setContentsMargins(0, 0, 0, 0);
    add_btn_ = new QPushButton("Add Entry");
    remove_btn_ = new QPushButton("Remove Entry");
    btn_layout->addWidget(add_btn_);
    btn_layout->addWidget(remove_btn_);
    btn_layout->addStretch();
    layout->addLayout(btn_layout);

    connect(add_btn_, &QPushButton::clicked, this, &LdfTableWidget::on_add);
    connect(remove_btn_, &QPushButton::clicked, this, &LdfTableWidget::on_remove);
    connect(table_, &QTableWidget::cellChanged, this, [this](int row, int col) {
        const QString text = table_->item(row, col)->text();
        if (col == 0) emit key_edited(row, from_cell(text));
        else if (col == 1) emit type_edited(row, ldf_type_from_display(text));
        else emit value_edited(row, from_cell(text));
    });
}

void LdfTableWidget::set_entries(const std::vector<lu::assets::LdfEntry>& entries) {
    table_->blockSignals(true);
    table_->setColumnCount(3);
    table_->setHorizontalHeaderLabels({"Key", "Type", "Value"});
    table_->setItemDelegateForColumn(1, new LdfTypeDelegate(table_));
    table_->setRowCount(static_cast<int>(entries.size()));
    for (int i = 0; i < static_cast<int>(entries.size()); ++i) {
        auto& e = entries[i];
        table_->setItem(i, 0, new QTableWidgetItem(to_cell(e.key)));
        table_->setItem(i, 1, new QTableWidgetItem(ldf_type_display(e.type == lu::assets::LdfType::Unknown ? e.type_id : static_cast<int>(e.type))));
        table_->setItem(i, 2, new QTableWidgetItem(to_cell(e.raw_value)));
    }
    table_->blockSignals(false);
}

void LdfTableWidget::set_config(const lu::assets::LdfConfig& config) {
    table_->blockSignals(true);
    table_->setColumnCount(3);
    table_->setHorizontalHeaderLabels({"Key", "Type", "Value"});
    table_->setItemDelegateForColumn(1, new LdfTypeDelegate(table_));
    table_->setRowCount(static_cast<int>(config.size()));
    for (int i = 0; i < static_cast<int>(config.size()); ++i) {
        table_->setItem(i, 0, new QTableWidgetItem(to_cell(config[i].first)));
        const auto& val = config[i].second;
        auto colon = val.find(':');
        if (colon != std::string::npos) {
            int type_id = std::atoi(val.substr(0, colon).c_str());
            table_->setItem(i, 1, new QTableWidgetItem(ldf_type_display(type_id)));
            table_->setItem(i, 2, new QTableWidgetItem(to_cell(val.substr(colon + 1))));
        } else {
            table_->setItem(i, 1, new QTableWidgetItem(ldf_type_display(-1)));
            table_->setItem(i, 2, new QTableWidgetItem(to_cell(val)));
        }
    }
    table_->blockSignals(false);
}

void LdfTableWidget::clear() {
    table_->setRowCount(0);
}

void LdfTableWidget::on_add() {
    int row = table_->rowCount();
    table_->blockSignals(true);
    table_->insertRow(row);
    table_->setItem(row, 0, new QTableWidgetItem("new_key"));
    table_->setItem(row, 1, new QTableWidgetItem(ldf_type_display(0)));
    table_->setItem(row, 2, new QTableWidgetItem(""));
    table_->blockSignals(false);
    emit entry_added();
}

void LdfTableWidget::on_remove() {
    int row = table_->currentRow();
    if (row < 0) return;
    table_->removeRow(row);
    emit entry_removed(row);
}

} // namespace lu_widgets
