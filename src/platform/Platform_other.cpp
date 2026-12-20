#include "Platform.h"
#include "../AppIcon.h"

#include <QAction>
#include <QApplication>
#include <QMainWindow>
#include <QMenu>
#include <QMenuBar>

// Windows and Linux.
namespace Platform {

void setupApplication(QApplication &app)
{
	// Set once here rather than per window: QWidget::windowIcon() falls back to the application
	// icon, so this covers the main window, the dialogs, and every log view floated out into a
	// top-level window by the docking system - including any added later.
	//
	// Not done on macOS: see Platform_macos.cpp for what it would do to the Dock.
	app.setWindowIcon(appIcon());
}

bool macLayout()
{
	return false;
}

void orderShortcuts(QList<QKeySequence> &)
{
	// Qt already lists the native sequence first.
}

void addHelpActions(QMainWindow *window, QMenu *, const QList<QAction*> &updateActions,
	QAction *aboutAction)
{
	QMenu *helpMenu = new QMenu("&Help", window);
	helpMenu->addActions(updateActions);
	helpMenu->addSeparator();
	helpMenu->addAction(aboutAction);

	window->menuBar()->addMenu(helpMenu);
}

}
