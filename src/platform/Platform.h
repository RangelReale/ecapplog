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

// Whether the windows follow the Mac layout: a toolbar in the title bar, flat tab strips and category
// headings in a tint of the accent colour. The shared code asks this instead of asking which
// platform it runs on, so the whole layout can be looked at anywhere by returning true.
bool macLayout();

// Puts the sequence the platform's users expect first, since that is the one a menu shows.
void orderShortcuts(QList<QKeySequence> &shortcuts);

// Adds the items about the application itself to whichever menu the platform shows them from: a Help
// menu, or on macOS the application menu.
void addHelpActions(QMainWindow *window, QMenu *editMenu, const QList<QAction*> &updateActions,
	QAction *aboutAction);

}
