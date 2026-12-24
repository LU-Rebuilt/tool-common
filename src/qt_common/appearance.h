#pragma once
// appearance.h — light or dark, whatever the system has. One choice for all LU-Rebuilt tools.

class QMenu;
class QMenuBar;

namespace qt_common {

enum class Appearance { System, Light, Dark };

Appearance appearance();  // the one in use
// Changes the open windows at once, and is remembered for the next start.
void setAppearance(Appearance choice);

// What was chosen the last time. Call it before the first widget is made: until the program runs,
// Qt gives new colors only to widgets that come later.
void applyAppearance();

// "Appearance" in the View menu, which is made before "Help" if there is none. Call it when the
// menus are complete.
QMenu* addAppearanceMenu(QMenuBar* bar);

} // namespace qt_common
