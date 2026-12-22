#pragma once

#include <QDoubleSpinBox>

namespace lu_widgets {

// Spin box for a stored 32-bit float. Shows the shortest text that gives the same float
// back, keeps the float it was given bit for bit until the user changes it, and stores what
// the user types at full float precision. The mouse wheel only works while it has focus.
class FloatSpinBox : public QDoubleSpinBox {
    Q_OBJECT
public:
    explicit FloatSpinBox(QWidget* parent = nullptr);

    void set_float(float v);
    float get_float() const { return value_; }

signals:
    // The user finished changing the value. Unlike editingFinished, not sent when the box
    // only lost focus.
    void float_edited();

protected:
    QString textFromValue(double v) const override;
    double valueFromText(const QString& text) const override;
    QValidator::State validate(QString& text, int& pos) const override;
    void wheelEvent(QWheelEvent* event) override;

private:
    float value_ = 0;
    bool changed_ = false;
};

} // namespace lu_widgets
