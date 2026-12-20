#include "Platform.h"
#include "AttachedDialogs_macos.h"
#include "../AppStyle.h"

#include <QAction>
#include <QApplication>
#include <QMainWindow>
#include <QMenu>

#include <algorithm>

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

	// The native style, with tab strips of our own on top. It replaces Fusion, which was only here
	// because the native tabs did not scroll; TabWidget asks for that itself now.
	app.setStyle(new AppStyle);

	installAttachedDialogs(app);
}

bool macLayout()
{
	return true;
}

void orderShortcuts(QList<QKeySequence> &shortcuts)
{
	std::stable_partition(shortcuts.begin(), shortcuts.end(), [](const QKeySequence &shortcut) {
		// Qt::ControlModifier is the Command key here, so this picks the native sequence
		return shortcut.count() > 0 && (shortcut[0].keyboardModifiers() & Qt::ControlModifier);
	});
}

void addHelpActions(QMainWindow *, QMenu *editMenu, const QList<QAction*> &updateActions,
	QAction *aboutAction)
{
	// Parented to Edit rather than to a Help menu of its own, which is not the arbitrary choice it
	// looks like: Qt discards a menu once every one of its items has been merged away, and it does
	// so *before* the merge, so an About item alone in a Help menu is dropped along with the menu
	// and never reaches the application menu at all. Any menu with other items in it works, and the
	// role - not the parent - is what decides where the item ends up, so Edit keeps its own
	// contents and macOS still gets ECAppLog -> About ECAppLog.
	editMenu->addAction(aboutAction);

	// The same goes for the update items, which Mac applications keep below About. Their role has to
	// be there before they reach a menu, as About's has.
	for (QAction *action : updateActions)
	{
		action->setMenuRole(QAction::ApplicationSpecificRole);
		editMenu->addAction(action);
	}
}

}
