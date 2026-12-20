#include "Platform.h"
#include "../AppIcon.h"

#include <QAction>
#include <QApplication>
#include <QFontInfo>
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

int defaultFontSize()
{
	// QFontInfo resolves the size actually in use, unlike QFont::pointSize(), which returns -1 when
	// the platform font is specified in pixels (see the note in MainWindow::menuViewFont).
	return QFontInfo(qApp->font()).pointSize();
}

void orderShortcuts(QList<QKeySequence> &)
{
	// Qt already lists the native sequence first.
}

void addAboutAction(QMainWindow *window, QMenu *, QAction *aboutAction)
{
	QMenu *helpMenu = new QMenu("&Help", window);
	helpMenu->addAction(aboutAction);

	window->menuBar()->addMenu(helpMenu);
}

}
