#pragma once

#include "netdevil/common/ldf/ldf_types.h"
#include <QWidget>
#include <QTableWidget>
#include <QPushButton>

namespace lu_widgets {

class LdfTableWidget : public QWidget {
    Q_OBJECT
public:
    explicit LdfTableWidget(QWidget* parent = nullptr);

    void set_entries(const std::vector<lu::assets::LdfEntry>& entries);
    void set_config(const lu::assets::LdfConfig& config);
    void clear();

signals:
    // Sent for the user's changes only. The table shows the change already; the owner has to
    // apply it to its data.
    void entry_added();  // appended: key "new_key", WString, empty value
    void entry_removed(int row);
    void key_edited(int row, const std::string& key);
    void type_edited(int row, int type_id);
    void value_edited(int row, const std::string& raw_value);

private slots:
    void on_add();
    void on_remove();

private:
    QTableWidget* table_;
    QPushButton* add_btn_;
    QPushButton* remove_btn_;
};

} // namespace lu_widgets
