#include "float_spin_box.h"

#include <QLocale>
#include <QSignalBlocker>
#include <QWheelEvent>
#include <charconv>
#include <cmath>
#include <limits>

namespace lu_widgets {

FloatSpinBox::FloatSpinBox(QWidget* parent) : QDoubleSpinBox(parent) {
    // QDoubleSpinBox rounds to this many decimals; enough for every normal float.
    setDecimals(60);
    const double max = std::numeric_limits<float>::max();
    setRange(-max, max);
    setSingleStep(0.1);
    setFocusPolicy(Qt::StrongFocus);

    connect(this, &QDoubleSpinBox::valueChanged, this, [this](double v) {
        value_ = static_cast<float>(v);
        changed_ = true;
    });
    connect(this, &QDoubleSpinBox::editingFinished, this, [this]() {
        if (!changed_) return;
        changed_ = false;
        emit float_edited();
    });
}

void FloatSpinBox::set_float(float v) {
    const QSignalBlocker block(this);
    setValue(std::isfinite(v) ? v : 0.0f);
    value_ = v;
    changed_ = false;
    setToolTip(std::isfinite(v) ? QString() : QString("Stored value: %1").arg(static_cast<double>(v)));
}

QString FloatSpinBox::textFromValue(double v) const {
    char buf[64];
    auto r = std::to_chars(buf, buf + sizeof buf, static_cast<float>(v));
    return QString::fromLatin1(buf, static_cast<int>(r.ptr - buf));
}

double FloatSpinBox::valueFromText(const QString& text) const {
    return QLocale::c().toFloat(text.trimmed());
}

QValidator::State FloatSpinBox::validate(QString& text, int&) const {
    text.replace(',', '.');
    const QString t = text.trimmed();
    bool ok = false;
    const float v = QLocale::c().toFloat(t, &ok);
    if (ok && std::isfinite(v)) return QValidator::Acceptable;
    for (QChar c : t) {
        if (!QString("0123456789+-.eE").contains(c)) return QValidator::Invalid;
    }
    return QValidator::Intermediate;
}

void FloatSpinBox::wheelEvent(QWheelEvent* event) {
    if (hasFocus()) QDoubleSpinBox::wheelEvent(event);
    else event->ignore();
}

} // namespace lu_widgets
