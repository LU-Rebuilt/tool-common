#include "vec_edit_widget.h"
#include <QHBoxLayout>
#include <QLabel>

namespace lu_widgets {

VecEditWidget::VecEditWidget(int components, QWidget* parent)
    : QWidget(parent), components_(components) {
    auto* layout = new QHBoxLayout(this);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->setSpacing(4);

    const char* labels[] = {"X", "Y", "Z", "W"};
    for (int i = 0; i < components; ++i) {
        layout->addWidget(new QLabel(labels[i]));
        spins_[i] = new FloatSpinBox;
        layout->addWidget(spins_[i]);
        connect(spins_[i], &FloatSpinBox::float_edited, this, &VecEditWidget::value_changed);
    }
}

void VecEditWidget::set_vec3(const lu::assets::Vec3& v) {
    spins_[0]->set_float(v.x);
    spins_[1]->set_float(v.y);
    spins_[2]->set_float(v.z);
}

lu::assets::Vec3 VecEditWidget::get_vec3() const {
    return {spins_[0]->get_float(),
            spins_[1]->get_float(),
            spins_[2]->get_float()};
}

void VecEditWidget::set_quat(const lu::assets::Quat& q) {
    spins_[0]->set_float(q.x);
    spins_[1]->set_float(q.y);
    spins_[2]->set_float(q.z);
    if (components_ >= 4) spins_[3]->set_float(q.w);
}

lu::assets::Quat VecEditWidget::get_quat() const {
    lu::assets::Quat q;
    q.x = spins_[0]->get_float();
    q.y = spins_[1]->get_float();
    q.z = spins_[2]->get_float();
    q.w = (components_ >= 4) ? spins_[3]->get_float() : 1.0f;
    return q;
}

} // namespace lu_widgets
