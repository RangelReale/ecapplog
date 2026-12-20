#include "AttachedDialogs_macos.h"

#import <AppKit/AppKit.h>

#include <QApplication>
#include <QDialog>
#include <QEvent>
#include <QPointer>
#include <QTimer>

namespace {

NSWindow *nativeWindow(QWidget *widget)
{
	if (!widget) return nil;
	NSView *view = reinterpret_cast<NSView*>(widget->window()->winId());
	return view ? view.window : nil;
}

// The window a dialog belongs on top of, or null for one that stands by itself, such as the detail
// windows. A dialog of a dialog is left alone as well: the one below it is attached already.
QWidget *ownerOf(const QDialog *dialog)
{
	// exec() marks a dialog with WA_ShowModal before it sets the modality.
	const bool modal = dialog->windowModality() != Qt::NonModal
		|| dialog->testAttribute(Qt::WA_ShowModal);
	if (!modal || !dialog->parentWidget()) return nullptr;

	QWidget *owner = dialog->parentWidget()->window();
	if (!owner->isVisible() || qobject_cast<QDialog*>(owner)) return nullptr;
	return owner;
}

class AttachFilter : public QObject
{
public:
	using QObject::QObject;

protected:
	bool eventFilter(QObject *watched, QEvent *event) override
	{
		if (event->type() != QEvent::Show && event->type() != QEvent::Hide) return false;

		QDialog *dialog = qobject_cast<QDialog*>(watched);
		if (!dialog) return false;

		if (event->type() == QEvent::Hide)
		{
			NSWindow *child = nativeWindow(dialog);
			if (child && child.parentWindow) [child.parentWindow removeChildWindow:child];
			return false;
		}

		if (QWidget *owner = ownerOf(dialog))
		{
			// The native window comes on screen after this event.
			QPointer<QDialog> child(dialog);
			QPointer<QWidget> parent(owner);
			QTimer::singleShot(0, this, [child, parent] {
				// A dialog that stands in for a native one, such as a file panel, stays off screen,
				// and attaching it would show it.
				if (!child || !parent || !child->isVisible()
					|| child->testAttribute(Qt::WA_DontShowOnScreen)) return;

				NSWindow *childWindow = nativeWindow(child);
				NSWindow *parentWindow = nativeWindow(parent);
				if (childWindow && parentWindow && !childWindow.parentWindow)
					[parentWindow addChildWindow:childWindow ordered:NSWindowAbove];
			});
		}
		return false;
	}
};

}

namespace Platform {

void installAttachedDialogs(QApplication &app)
{
	app.installEventFilter(new AttachFilter(&app));
}

}
