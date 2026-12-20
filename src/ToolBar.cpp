#include "ToolBar.h"
#include "LineIcon.h"

#include <QAction>
#include <QLineEdit>
#include <QMouseEvent>

namespace {

// "Name (shortcut)", with the shortcut the way the system writes it. A menu shows its shortcuts; a
// button with nothing but a picture has to say both.
QString withShortcut(const QAction *action)
{
	// without the mnemonic marker and the ellipsis that belong in a menu
	QString name = action->text();
	name.remove(QLatin1Char('&'));
	if (name.endsWith(QLatin1String("..."))) name.chop(3);

	if (action->shortcut().isEmpty()) return name;
	return QString("%1 (%2)").arg(name, action->shortcut().toString(QKeySequence::NativeText));
}

}

ToolBar::ToolBar(const QList<QAction*> &left, QAction *find, const QList<QAction*> &right,
	QWidget *parent) : QToolBar("Toolbar", parent), _find(find)
{
	setObjectName("toolbar");
	setMovable(false);
	setFloatable(false);
	setIconSize(QSize(16, 16));
	setToolButtonStyle(Qt::ToolButtonIconOnly);
	// The default menu offers to hide the toolbar, and nothing in the menus would bring it back.
	setContextMenuPolicy(Qt::PreventContextMenu);

	for (QAction *action : left + right)
	{
		action->setToolTip(withShortcut(action));
		action->setIconVisibleInMenu(false);
	}

	addActions(left);
	addSpacer();

	// Looks like a search field, but only opens the Find dialog, which has the real one and its
	// options. It takes no focus, because the focus is what says which log view to search.
	_findField = new QLineEdit;
	_findField->setReadOnly(true);
	_findField->setFocusPolicy(Qt::NoFocus);
	_findField->setCursor(Qt::PointingHandCursor);
	_findField->setContextMenuPolicy(Qt::PreventContextMenu);
	_findField->setPlaceholderText(withShortcut(find));
	_findField->setMinimumWidth(160);
	_findField->setMaximumWidth(420);
	_findField->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
	_findField->installEventFilter(this);
	// The icon is a button of its own, whose clicks the event filter does not see.
	connect(_findField->addAction(lineIcon(LineIcon::Search), QLineEdit::LeadingPosition),
		&QAction::triggered, find, &QAction::trigger);
	addWidget(_findField);

	addSpacer();
	addActions(right);
}

// Takes the width that is left, so the field stays in the middle.
void ToolBar::addSpacer()
{
	QWidget *spacer = new QWidget;
	spacer->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Preferred);
	addWidget(spacer);
}

bool ToolBar::eventFilter(QObject *watched, QEvent *event)
{
	if (watched == _findField && event->type() == QEvent::MouseButtonPress
		&& static_cast<QMouseEvent*>(event)->button() == Qt::LeftButton)
	{
		_find->trigger();
		return true;
	}
	return QToolBar::eventFilter(watched, event);
}
