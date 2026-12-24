#include "appearance.h"

#include <QActionGroup>
#include <QApplication>
#include <QMenu>
#include <QMenuBar>
#include <QPainter>
#include <QPalette>
#include <QProxyStyle>
#include <QSettings>
#include <QStyle>
#include <QStyleHints>
#include <QStyleOption>

#include <utility>

namespace qt_common {

namespace {

Appearance current = Appearance::System;

// Shared by the tools, whatever each is called
QSettings settings() { return QSettings(QSettings::defaultFormat(), QSettings::UserScope, "LU-Rebuilt", "Appearance"); }

QPalette colors(bool dark) {
    const QColor window = dark ? QColor(45, 45, 48) : QColor(240, 240, 240), base = dark ? QColor(30, 30, 32) : QColor(255, 255, 255),
                 text = dark ? QColor(230, 230, 230) : QColor(20, 20, 20), faint = dark ? QColor(125, 125, 128) : QColor(135, 135, 135);
    // All shades of the frames and buttons follow from these two
    QPalette p(dark ? QColor(56, 56, 60) : QColor(240, 240, 240), window);
    for (const auto role : {QPalette::WindowText, QPalette::Text, QPalette::ButtonText, QPalette::ToolTipText}) {
        p.setColor(role, text);
        p.setColor(QPalette::Disabled, role, faint);
    }
    p.setColor(QPalette::Base, base);
    p.setColor(QPalette::Disabled, QPalette::Base, window);
    p.setColor(QPalette::AlternateBase, dark ? QColor(38, 38, 41) : QColor(246, 246, 246));
    p.setColor(QPalette::ToolTipBase, dark ? QColor(60, 60, 64) : QColor(255, 255, 225));
    p.setColor(QPalette::PlaceholderText, faint);
    p.setColor(QPalette::BrightText, dark ? QColor(255, 110, 110) : QColor(200, 0, 0));
    p.setColor(QPalette::Highlight, dark ? QColor(45, 110, 180) : QColor(48, 140, 198));
    p.setColor(QPalette::Disabled, QPalette::Highlight, dark ? QColor(80, 80, 84) : QColor(190, 190, 190));
    p.setColor(QPalette::HighlightedText, Qt::white);
    p.setColor(QPalette::Link, dark ? QColor(100, 170, 240) : QColor(0, 90, 180));
    p.setColor(QPalette::LinkVisited, dark ? QColor(180, 140, 230) : QColor(110, 60, 160));
    return p;
}

// Later versions of Qt pick the frame of a check box by the system's scheme, whatever the palette:
// on a dark system it is white in a light window. So it gets one from the palette.
class Style : public QProxyStyle {
public:
    Style() : QProxyStyle("Fusion") {}

    void drawPrimitive(PrimitiveElement element, const QStyleOption* option, QPainter* painter, const QWidget* widget) const override {
        QProxyStyle::drawPrimitive(element, option, painter, widget);
        if (element != PE_IndicatorCheckBox && element != PE_IndicatorItemViewItemCheck) return;
        const QColor window = option->palette.color(QPalette::Window);
        painter->save();
        painter->setRenderHint(QPainter::Antialiasing, false);
        painter->setBrush(Qt::NoBrush);
        painter->setPen(window.lightness() < 128 ? window.lighter(200) : window.darker(150));
        painter->drawRect(option->rect.adjusted(0, 0, -1, -1));
        painter->restore();
    }
};

// Where Qt can be told, the system's own part of the window, such as its title, goes along.
void tell_qt([[maybe_unused]] Appearance choice) {
#if QT_VERSION >= QT_VERSION_CHECK(6, 8, 0)
    const auto scheme = choice == Appearance::Dark ? Qt::ColorScheme::Dark : choice == Appearance::Light ? Qt::ColorScheme::Light : Qt::ColorScheme::Unknown;
    static Qt::ColorScheme told = Qt::ColorScheme::Unknown;
    if (std::exchange(told, scheme) != scheme) QGuiApplication::styleHints()->setColorScheme(scheme);
#endif
}

void apply(Appearance choice) {
    static const QString system_style = QApplication::style()->name();  // before the first change
    static bool own_colors = false;
    [[maybe_unused]] static const bool watching = [] {
        // The system can change while the tool runs, e.g. in the evening
        QObject::connect(QGuiApplication::styleHints(), &QStyleHints::colorSchemeChanged, qApp, [] { if (current == Appearance::System) apply(current); });
        return true;
    }();
    current = choice;
    tell_qt(choice);
    if (choice == Appearance::System) {
        if (own_colors) {
            QApplication::setStyle(system_style);
            QApplication::setPalette(QPalette());
            own_colors = false;
        }
        // Not every style of Qt's goes along with a dark system: that of Windows 10 stays light
        const bool dark = QApplication::palette().color(QPalette::Base).lightness() < 128;
        if (QGuiApplication::styleHints()->colorScheme() != Qt::ColorScheme::Dark || dark) return;
    }
    // The systems' own styles draw with colors of their own; this one uses the palette
    QApplication::setStyle(new Style);
    QApplication::setPalette(colors(choice != Appearance::Light));
    own_colors = true;
}

} // namespace

Appearance appearance() { return current; }

void setAppearance(Appearance choice) {
    apply(choice);
    settings().setValue("appearance", choice == Appearance::Dark ? "dark" : choice == Appearance::Light ? "light" : "system");
}

void applyAppearance() {
    const QString saved = settings().value("appearance").toString();
    apply(saved == "dark" ? Appearance::Dark : saved == "light" ? Appearance::Light : Appearance::System);
}

QMenu* addAppearanceMenu(QMenuBar* bar) {
    QMenu* view = nullptr;
    QAction* help = nullptr;
    for (QAction* a : bar->actions()) {
        const QString name = a->text().remove('&');
        if (name == "View") view = a->menu();
        if (name == "Help") help = a;
    }
    if (!view) {
        view = new QMenu("&View", bar);
        if (help) bar->insertMenu(help, view);
        else bar->addMenu(view);
    } else if (!view->isEmpty()) {
        view->addSeparator();
    }
    auto* menu = view->addMenu("&Appearance");
    auto* group = new QActionGroup(menu);
    for (const auto& [name, choice] : {std::pair("Follow &system", Appearance::System), {"&Light", Appearance::Light}, {"&Dark", Appearance::Dark}}) {
        auto* action = menu->addAction(name);
        action->setCheckable(true);
        action->setChecked(choice == current);
        group->addAction(action);
        QObject::connect(action, &QAction::triggered, menu, [choice = choice] { setAppearance(choice); });
    }
    return menu;
}

} // namespace qt_common
