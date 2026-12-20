#pragma once

#include <QKeySequence>
#include <QList>

class QAction;
class QApplication;
class QMainWindow;
class QMenu;

// Everything the application does differently from one platform to the next, one implementation per
// file: Platform_macos.cpp, and Platform_other.cpp for Windows and Linux. CMake compiles exactly one
// of them. Keep it that way rather than adding an #ifdef to a shared file: CI decides which
// platforms a pull request has to build from the names of the files it changes, and it cannot see
// inside one.
namespace Platform {

// Style and icon of the whole application. Called once, before the first window is created.
void setupApplication(QApplication &app);

// Point size the interface starts with until the user picks another one.
int defaultFontSize();

// Puts the sequence the platform's users expect first, since that is the one a menu shows.
void orderShortcuts(QList<QKeySequence> &shortcuts);

// Adds the About item to whichever menu the platform can show it from.
void addAboutAction(QMainWindow *window, QMenu *editMenu, QAction *aboutAction);

}
