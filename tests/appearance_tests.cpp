// The Appearance menu: where it goes, that open and new windows follow it, and that it is remembered.

#include "appearance.h"

#include <QApplication>
#include <QCheckBox>
#include <QMainWindow>
#include <QMenu>
#include <QMenuBar>
#include <QPushButton>
#include <QSettings>
#include <QStyle>
#include <QStyleOptionButton>
#include <QTemporaryDir>
#include <QTimer>
#include <cstdio>
#include <cstdlib>

using namespace qt_common;

static int failures = 0;
#define CHECK(x) do { if (!(x)) { std::printf("%s:%d: failed: %s\n", __FILE__, __LINE__, #x); ++failures; } } while (0)

int main(int argc, char** argv) {
    QTemporaryDir dir;  // not the user's own settings
    QSettings::setDefaultFormat(QSettings::IniFormat);
    QSettings::setPath(QSettings::IniFormat, QSettings::UserScope, dir.path());
    QApplication app(argc, argv);
    const QString own_style = app.style()->name();
    const QColor own_base = app.palette().color(QPalette::Base);
    applyAppearance();

    QMainWindow window;
    window.menuBar()->addMenu("&File");
    window.menuBar()->addMenu("&Help");
    auto* button = new QPushButton("x", &window);
    const auto choices = addAppearanceMenu(window.menuBar())->actions();
    window.show();

    QTimer::singleShot(0, &app, [&] {
        auto choose = [&](int i) {
            choices[i]->trigger();
            QApplication::processEvents();
        };
        auto text = [&] { return button->palette().color(QPalette::ButtonText).lightness(); };
        auto base = [&] { return app.palette().color(QPalette::Base); };
        const int own_text = text();
        CHECK(choices.size() == 3 && choices[0]->isChecked() && appearance() == Appearance::System && app.style()->name() == own_style);
        const auto menus = window.menuBar()->actions();
        CHECK(menus.size() == 3 && menus[1]->text() == "&View");  // before Help
        choose(2);
        CHECK(appearance() == Appearance::Dark && base().lightness() < 60 && text() > 200 && choices[2]->isChecked() && !choices[0]->isChecked());
        choose(1);
        CHECK(appearance() == Appearance::Light && base().lightness() > 240 && text() < 60);
        // A box has a frame, on whatever system
        auto frame = [&] {
            QCheckBox box;
            box.resize(box.sizeHint());
            const QImage image = box.grab().toImage();
            QStyleOptionButton option;
            option.initFrom(&box);
            const QRect r = box.style()->subElementRect(QStyle::SE_CheckBoxIndicator, &option, &box);
            const double scale = image.devicePixelRatio();
            const int at = image.pixelColor(static_cast<int>(r.left() * scale), static_cast<int>(r.center().y() * scale)).lightness();
            return std::abs(at - box.palette().color(QPalette::Window).lightness());
        };
        CHECK(frame() > 40);
        choose(2);
        CHECK(frame() > 25);
        choose(0);
        CHECK(app.style()->name() == own_style && base() == own_base && text() == own_text);

        // The next start, and a tool that has a View menu
        choose(2);
        setAppearance(Appearance::System);
        choose(2);
        QMainWindow next;
        auto* view = next.menuBar()->addMenu("&View");
        view->addAction("x");
        const auto again = addAppearanceMenu(next.menuBar())->actions();
        applyAppearance();
        CHECK(next.menuBar()->actions().size() == 1 && view->actions().size() == 3 && again[2]->isChecked());
        CHECK(appearance() == Appearance::Dark && next.palette().color(QPalette::WindowText).lightness() > 200);

        std::printf(failures ? "%d failed\n" : "all passed\n", failures);
        app.exit(failures != 0);
    });
    return app.exec();
}
