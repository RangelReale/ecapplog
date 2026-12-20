#include "Platform.h"

#include <QAction>
#include <QApplication>
#include <QMainWindow>
#include <QMenu>
#include <QStyleFactory>

#include <algorithm>

namespace {

const int MAC_DEFAULT_FONT_SIZE = 16;

}

namespace Platform {

void setupApplication(QApplication &app)
{
	// No setWindowIcon here, and the omission is load-bearing rather than a micro-optimisation. Qt
	// maps it onto NSApplication's applicationIconImage, which is the Dock tile - so the call would
	// *replace* the bundle's ecapplog.icns with the full-bleed artwork from the Qt resource. Since
	// Big Sur every Dock icon is drawn at 824 in a 1024 canvas, and the .icns is the only one of the
	// two that carries that margin; letting the resource win makes ecapplog render visibly larger
	// than every neighbouring icon. macOS loses nothing here: it takes the Dock and Finder icon from
	// the bundle, and does not draw a window icon in title bars at all.

	// Use "fusion" style on Mac to have scrollable tabs in QTabWidget
	app.setStyle(QStyleFactory::create("Fusion"));
}

// macOS is the only platform whose font we override: the system font reads small next to the Fusion
// style substituted above. Everywhere else the platform font is the right starting point.
int defaultFontSize()
{
	return MAC_DEFAULT_FONT_SIZE;
}

void orderShortcuts(QList<QKeySequence> &shortcuts)
{
	std::stable_partition(shortcuts.begin(), shortcuts.end(), [](const QKeySequence &shortcut) {
		// Qt::ControlModifier is the Command key here, so this picks the native sequence
		return shortcut.count() > 0 && (shortcut[0].keyboardModifiers() & Qt::ControlModifier);
	});
}

void addAboutAction(QMainWindow *, QMenu *editMenu, QAction *aboutAction)
{
	// Parented to Edit rather than to a Help menu of its own, which is not the arbitrary choice it
	// looks like: Qt discards a menu once every one of its items has been merged away, and it does
	// so *before* the merge, so an About item alone in a Help menu is dropped along with the menu
	// and never reaches the application menu at all. Any menu with other items in it works, and the
	// role - not the parent - is what decides where the item ends up, so Edit keeps its own
	// contents and macOS still gets ECAppLog -> About ECAppLog.
	editMenu->addAction(aboutAction);
}

}
