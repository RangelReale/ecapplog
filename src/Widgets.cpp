#include "Widgets.h"
#include "platform/Platform.h"

#include <QTabBar>
#include <QAction>
#include <QEvent>
#include <QMenu>
#include <QMouseEvent>
#include <QPainter>
#include <QPointer>
#include <QStyle>
#include <QToolButton>
#include <QWheelEvent>

// One mouse wheel notch, in the eighths of a degree that QWheelEvent::angleDelta
// reports. One notch pans the strip by one tab.
#define WHEEL_STEP 120

// How much of the accent colour a TintedLabel mixes into the window colour.
#define TINT_STRENGTH 0.20

void TintedLabel::paintEvent(QPaintEvent *event)
{
	const QColor window = palette().color(QPalette::Active, QPalette::Window);
	// the active group, so the band keeps its colour while another window is in front
	const QColor accent = palette().color(QPalette::Active, QPalette::Highlight);
	const auto mix = [](int from, int to) { return qRound(from + ((to - from) * TINT_STRENGTH)); };

	QPainter painter(this);
	painter.fillRect(rect(), QColor(mix(window.red(), accent.red()), mix(window.green(), accent.green()),
		mix(window.blue(), accent.blue())));
	painter.end();

	QLabel::paintEvent(event);
}

namespace {

// The Windows 11 style draws the menu arrow over the end of the text, so this leaves it room - on both
// sides, because the text is centred. Through sizeHint, since that is all a QTabWidget asks of the
// widget in its corner. The flat button of the Mac layout gets its room from AppStyle.
class TabListButton : public QToolButton
{
public:
	using QToolButton::QToolButton;

	QSize sizeHint() const override
	{
		const QSize hint = QToolButton::sizeHint();
		if (autoRaise()) return hint;
		return hint + QSize(2 * style()->pixelMetric(QStyle::PM_MenuButtonIndicator, nullptr, this), 0);
	}
};

}

TabWidget::TabWidget(QWidget *parent) : QTabWidget(parent)
{
    tabBar()->installEventFilter(this);

    // Both follow the style otherwise, and the macOS one shortens the names and then squeezes the
    // tabs instead of scrolling them. With a category per log source the names have to stay readable,
    // so a strip that overflows scrolls on every platform.
    setUsesScrollButtons(true);
    setElideMode(Qt::ElideNone);

    // Without the frame that the macOS style draws around the pages.
    setDocumentMode(Platform::macLayout());
}

// Once the strip overflows it scrolls, and whatever sits off the end is easy to forget
// is there at all - with a category per log source there can be a lot of it. The corner
// button always shows how many tabs exist, and drops down the whole list so one can be
// reached without panning the strip to find it.
void TabWidget::enableTabList()
{
    if (_tabList)
        return;

    // Framed rather than flat: the strip already has the red per-tab count badges in
    // it, and a bare number next to those reads as one more badge instead of
    // something to click.
    _tabList = new TabListButton(this);
    _tabList->setPopupMode(QToolButton::InstantPopup);
    _tabList->setToolButtonStyle(Qt::ToolButtonTextOnly);
    // The Mac layout has no framed buttons, and draws the arrow beside the number, which is enough to
    // tell it from a badge.
    _tabList->setAutoRaise(Platform::macLayout());

    // Categories appear and disappear as logs arrive, so the list is built when it is
    // asked for rather than kept in sync with the strip.
    QMenu *menu = new QMenu(_tabList);
    connect(menu, &QMenu::aboutToShow, this, &TabWidget::buildTabListMenu);
    _tabList->setMenu(menu);

    setCornerWidget(_tabList, Qt::TopRightCorner);

    // setCornerWidget only shows what it is handed if the tab widget is itself
    // visible, and here it is still being constructed, so the button has to be shown
    // by hand or it never appears at all.
    _tabList->show();

    updateTabList();
}

void TabWidget::tabInserted(int index)
{
	QTabWidget::tabInserted(index);
	updateTabList();
}

void TabWidget::tabRemoved(int index)
{
	QTabWidget::tabRemoved(index);
	updateTabList();
}

void TabWidget::updateTabList()
{
	if (!_tabList)
		return;

	const int tabs = count();
	_tabList->setText(QString::number(tabs));
	_tabList->setToolTip(tabs == 1 ? QString("1 tab") : QString("%1 tabs").arg(tabs));

	// An empty strip does happen: Edit > Clear empties a window, and a window created
	// to receive an application moved into it starts out with nothing. Disable the
	// button rather than hide it, so the width available to the tabs stays put instead
	// of the strip reflowing every time a window empties and fills again.
	_tabList->setEnabled(tabs > 0);
}

void TabWidget::buildTabListMenu()
{
	QMenu *menu = _tabList->menu();
	menu->clear();

	for (int i = 0; i < count(); ++i)
	{
		// The text is an application or category name, and & is a mnemonic marker in
		// menu text, so it has to be doubled the way refreshHighlightMenu does.
		QString label(tabText(i));
		label.replace("&", "&&");

		QAction *action = menu->addAction(label);
		action->setCheckable(true);
		action->setChecked(i == currentIndex());

		// A category can arrive or be closed while the menu sits open, which shifts
		// the indexes out from under it, so the tab is looked up again by its page
		// when the action actually fires. The QPointer covers the page having been
		// destroyed in the meantime, which leaves the entry doing nothing.
		QPointer<QWidget> page(widget(i));
		connect(action, &QAction::triggered, this, [this, page] {
			const int index = page ? indexOf(page) : -1;
			if (index >= 0)
				setCurrentIndex(index);
		});
	}
}

bool TabWidget::eventFilter(QObject *o, QEvent *e)
{
	if (o == tabBar() && e->type() == QEvent::MouseButtonPress) {
		QMouseEvent *mouseEvent = static_cast<QMouseEvent *>(e);
        if (mouseEvent->button() == Qt::MiddleButton) {
            emit tabCloseRequested(tabBar()->tabAt(mouseEvent->position().toPoint()));
            return true;
        }
	}
	if (o == tabBar() && e->type() == QEvent::Wheel) {
		QWheelEvent *wheelEvent = static_cast<QWheelEvent *>(e);

		// Whichever axis dominates drives the strip, so a horizontal two-finger
		// swipe pans it just as a vertical one does.
		const QPoint angle = wheelEvent->angleDelta();
		const int delta = qAbs(angle.x()) > qAbs(angle.y()) ? angle.x() : angle.y();
		if (delta == 0)
			return true;

		// A trackpad gesture arrives as a burst of small deltas, so spend them a
		// notch at a time and carry the remainder instead of stepping once per
		// event — otherwise a single swipe flies across the whole strip. A new
		// gesture, or a reversal mid-gesture, starts the count over so the change
		// of direction is not damped by travel left over from the old one.
		if (wheelEvent->phase() == Qt::ScrollBegin || (delta < 0) != (_wheelDelta < 0))
			_wheelDelta = 0;
		_wheelDelta += delta;

		// Negative delta moves forward through the strip, matching the convention
		// ADS uses for its own dock tab bar (CDockAreaTabBar::wheelEvent).
		scrollTabBar(-(_wheelDelta / WHEEL_STEP));
		_wheelDelta %= WHEEL_STEP;

		// Always consume it, even when nothing moved. On Windows and Linux
		// QTabBar::wheelEvent is not the no-op it is on macOS — it would change the
		// current tab, and this is meant to pan the strip without disturbing the
		// selection on every platform.
		return true;
	}
	return QTabWidget::eventFilter(o, e);
}

bool TabWidget::scrollTabBar(int steps)
{
	if (steps == 0)
		return false;

	// QTabBar keeps its scroll offset in QTabBarPrivate with no public accessor, and
	// makeVisible() is private as well, so the only way to pan the strip from outside
	// is the pair of arrow buttons the style puts at either end of it: clicking one
	// runs QTabBarPrivate::_q_scrollTabs(), which advances by exactly one tab.
	//
	// Qt 6 names the two buttons. Should a later Qt rename them we find nothing and do
	// nothing, which costs the wheel gesture and nothing else.
	QToolButton *left = tabBar()->findChild<QToolButton *>("ScrollLeftButton", Qt::FindDirectChildrenOnly);
	QToolButton *right = tabBar()->findChild<QToolButton *>("ScrollRightButton", Qt::FindDirectChildrenOnly);
	if (!left || !right)
		return false;

	// Qt disables the arrow at whichever end the strip has already reached, and
	// QAbstractButton::click() does nothing on a disabled button, so running off
	// either end needs no bounds checking here. Both arrows are disabled while every
	// tab fits, which is what makes the wheel a no-op on a strip with no overflow.
	QToolButton *button = steps < 0 ? left : right;
	bool scrolled = false;
	for (int i = 0; i < qAbs(steps) && button->isEnabled(); ++i) {
		button->click();
		scrolled = true;
	}
	return scrolled;
}
