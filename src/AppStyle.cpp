#include "AppStyle.h"

#include <QCursor>
#include <QEvent>
#include <QFormLayout>
#include <QPainter>
#include <QPushButton>
#include <QStyleOption>
#include <QTabBar>
#include <QToolBar>
#include <QToolButton>

namespace {

const qreal CORNER_RADIUS = 5.0;

// Opacity of the two fills, out of 255. They are the text colour made mostly transparent, so the
// same numbers work on a light and on a dark window.
const int HOVER_ALPHA = 18;
const int STRONG_ALPHA = 36;

QColor fill(const QPalette &palette, int alpha)
{
	QColor color = palette.color(QPalette::WindowText);
	color.setAlpha(alpha);
	return color;
}

// Always the active group: in a window that is not the front one the inactive highlight is a grey
// that would leave the current tab hard to tell from one under the mouse.
QColor selectedFill(const QPalette &palette)
{
	return palette.color(QPalette::Active, QPalette::Highlight);
}

QColor selectedText(const QPalette &palette)
{
	return palette.color(QPalette::Active, QPalette::HighlightedText);
}

void fillRounded(QPainter *painter, const QRectF &rect, const QColor &color)
{
	painter->save();
	painter->setRenderHint(QPainter::Antialiasing);
	painter->setPen(Qt::NoPen);
	painter->setBrush(color);
	painter->drawRoundedRect(rect, CORNER_RADIUS, CORNER_RADIUS);
	painter->restore();
}

bool isTabScroller(const QWidget *widget)
{
	return widget && qobject_cast<const QToolButton*>(widget)
		&& qobject_cast<const QTabBar*>(widget->parentWidget());
}

// Tool buttons in a toolbar keep the platform's look, which on macOS belongs to the title bar. The
// arrows of a strip that overflows are not marked as auto-raise, and are flat all the same.
bool isFlatToolButton(const QStyleOption *option, const QWidget *widget)
{
	if (isTabScroller(widget)) return true;
	if (!(option->state & QStyle::State_AutoRaise)) return false;
	return !widget || !qobject_cast<const QToolBar*>(widget->parentWidget());
}

// What is behind the label of a flat button: nothing, until the mouse is over it.
void drawFlatPanel(QPainter *painter, const QStyleOption *option, const QWidget *widget)
{
	// The arrows of a strip that overflows sit on top of its last tab, whose count would show through.
	if (isTabScroller(widget))
		painter->fillRect(option->rect, option->palette.color(QPalette::Window));

	if (!(option->state & QStyle::State_Enabled)) return;
	if (option->state & (QStyle::State_Sunken | QStyle::State_On))
		fillRounded(painter, option->rect, fill(option->palette, STRONG_ALPHA));
	else if (option->state & QStyle::State_MouseOver)
		fillRounded(painter, option->rect, fill(option->palette, HOVER_ALPHA));
}

// The tab that holds a close button, or -1.
int tabOfButton(const QTabBar *bar, const QWidget *button)
{
	for (int i = 0; i < bar->count(); ++i)
	{
		if (bar->tabButton(i, QTabBar::RightSide) == button) return i;
	}
	return -1;
}

}

void AppStyle::drawComplexControl(ComplexControl control, const QStyleOptionComplex *option,
	QPainter *painter, const QWidget *widget) const
{
	const auto *button = qstyleoption_cast<const QStyleOptionToolButton*>(option);
	if (control != CC_ToolButton || !button || !isFlatToolButton(option, widget))
	{
		QProxyStyle::drawComplexControl(control, option, painter, widget);
		return;
	}

	drawFlatPanel(painter, button, widget);

	// Without the pressed state, which some styles draw as a shift or as inverted text.
	QStyleOptionToolButton label = *button;
	label.state &= ~(State_Sunken | State_On | State_Raised);

	// Room for the arrow of a button that opens a menu, beside the label instead of on top of it.
	if (button->features & QStyleOptionToolButton::HasMenu)
	{
		const int size = 8;
		QStyleOption arrow = *button;
		arrow.state &= ~(State_Sunken | State_On);
		arrow.rect = QRect(button->rect.right() - size - 4, button->rect.center().y() - (size / 2) + 1,
			size, size);
		drawPrimitive(PE_IndicatorArrowDown, &arrow, painter, widget);
		label.rect.setRight(arrow.rect.left());
	}
	drawControl(CE_ToolButtonLabel, &label, painter, widget);
}

void AppStyle::drawControl(ControlElement element, const QStyleOption *option, QPainter *painter,
	const QWidget *widget) const
{
	const auto *tab = qstyleoption_cast<const QStyleOptionTab*>(option);
	if (element == CE_TabBarTabShape && tab)
	{
		const QRectF rect = QRectF(tab->rect).adjusted(1.5, 2.5, -1.5, -2.5);
		if (tab->state & State_Selected)
			fillRounded(painter, rect, selectedFill(tab->palette));
		else if ((tab->state & State_Enabled) && (tab->state & State_MouseOver))
			fillRounded(painter, rect, fill(tab->palette, HOVER_ALPHA));
		return;
	}
	if (element == CE_TabBarTabLabel && tab)
	{
		// The macOS style picks the text colour for the fill it would have drawn itself, except in
		// document mode, where it takes the one from the palette.
		QStyleOptionTab label = *tab;
		label.documentMode = true;
		if (tab->state & State_Selected)
		{
			const QColor text = selectedText(tab->palette);
			for (const auto group : { QPalette::Active, QPalette::Inactive, QPalette::Disabled })
			{
				for (const auto role : { QPalette::WindowText, QPalette::ButtonText, QPalette::Text })
					label.palette.setColor(group, role, text);
			}
		}
		QProxyStyle::drawControl(element, &label, painter, widget);
		return;
	}
	QProxyStyle::drawControl(element, option, painter, widget);
}

void AppStyle::drawPrimitive(PrimitiveElement element, const QStyleOption *option, QPainter *painter,
	const QWidget *widget) const
{
	// Inside the docking system, whose style sheet makes Qt take the button apart before it gets here,
	// this is all of an arrow that drawComplexControl would have drawn.
	if (element == PE_PanelButtonTool && isTabScroller(widget))
	{
		drawFlatPanel(painter, option, widget);
		return;
	}

	if (element == PE_FrameTabBarBase)
	{
		// a hairline under the tabs instead of the platform's base
		painter->save();
		painter->setPen(fill(option->palette, STRONG_ALPHA));
		painter->drawLine(option->rect.bottomLeft(), option->rect.bottomRight());
		painter->restore();
		return;
	}

	if (element == PE_IndicatorTabClose)
	{
		if (!(option->state & State_Enabled)) return;

		// Shown on the current tab and on the one under the mouse, so a full strip is names and
		// counts rather than a row of crosses.
		const bool selected = option->state & State_Selected;
		bool shown = selected || (option->state & State_MouseOver);
		if (!shown && widget)
		{
			const QTabBar *bar = qobject_cast<const QTabBar*>(widget->parentWidget());
			const int index = bar ? tabOfButton(bar, widget) : -1;
			shown = index >= 0 && bar->underMouse()
				&& bar->tabRect(index).contains(bar->mapFromGlobal(QCursor::pos()));
		}
		if (!shown) return;

		QColor line = selected ? selectedText(option->palette)
			: option->palette.color(QPalette::WindowText);
		if (option->state & State_MouseOver)
		{
			QColor back(line);
			back.setAlpha((option->state & State_Sunken) ? STRONG_ALPHA * 3 : STRONG_ALPHA * 2);
			fillRounded(painter, option->rect, back);
		}
		line.setAlpha(200);

		painter->save();
		painter->setRenderHint(QPainter::Antialiasing);
		painter->setPen(QPen(line, 1.3, Qt::SolidLine, Qt::RoundCap));
		const QRectF cross = QRectF(0, 0, 7, 7)
			.translated(QRectF(option->rect).center() - QPointF(3.5, 3.5));
		painter->drawLine(cross.topLeft(), cross.bottomRight());
		painter->drawLine(cross.topRight(), cross.bottomLeft());
		painter->restore();
		return;
	}

	QProxyStyle::drawPrimitive(element, option, painter, widget);
}

QSize AppStyle::sizeFromContents(ContentsType type, const QStyleOption *option, const QSize &size,
	const QWidget *widget) const
{
	// a flat tool button needs no room for a bevel, but its menu arrow needs some
	if (type == CT_ToolButton && option && isFlatToolButton(option, widget))
	{
		const auto *button = qstyleoption_cast<const QStyleOptionToolButton*>(option);
		const bool menu = button && (button->features & QStyleOptionToolButton::HasMenu);
		return size + QSize(menu ? 24 : 10, 8);
	}
	if (type == CT_TabBarTab)
	{
		QSize tabSize = QProxyStyle::sizeFromContents(type, option, size, widget);
		tabSize.setHeight(qMax(tabSize.height(), size.height() + 12));
		return tabSize;
	}
	return QProxyStyle::sizeFromContents(type, option, size, widget);
}

int AppStyle::pixelMetric(PixelMetric metric, const QStyleOption *option, const QWidget *widget) const
{
	switch (metric)
	{
	case PM_TabBarTabOverlap:
		return 0;
	case PM_TabBarTabHSpace:
		return 24;
	case PM_TabCloseIndicatorWidth:
	case PM_TabCloseIndicatorHeight:
		return 16;
	default:
		return QProxyStyle::pixelMetric(metric, option, widget);
	}
}

int AppStyle::styleHint(StyleHint hint, const QStyleOption *option, const QWidget *widget,
	QStyleHintReturn *returnData) const
{
	switch (hint)
	{
	// On the right, where the category tabs carry their count.
	case SH_TabBar_CloseButtonPosition:
		return QTabBar::RightSide;
	case SH_TabBar_Alignment:
		return static_cast<int>(Qt::AlignLeft);
	// Forms fill their dialog, instead of the macOS habit of centring fields at their natural width.
	case SH_FormLayoutFieldGrowthPolicy:
		return QFormLayout::AllNonFixedFieldsGrow;
	case SH_FormLayoutFormAlignment:
		return static_cast<int>(Qt::AlignLeft | Qt::AlignTop);
	default:
		return QProxyStyle::styleHint(hint, option, widget, returnData);
	}
}

void AppStyle::polish(QWidget *widget)
{
	QProxyStyle::polish(widget);

	if (qobject_cast<QTabBar*>(widget) || qobject_cast<QToolButton*>(widget))
		widget->setAttribute(Qt::WA_Hover);
	if (qobject_cast<QTabBar*>(widget))
		widget->installEventFilter(this);
	// The ring is drawn outside the button, where a dialog's layout cuts it into stray bars. The
	// default button still shows by its colour.
	if (qobject_cast<QPushButton*>(widget))
		widget->setAttribute(Qt::WA_MacShowFocusRect, false);
}

void AppStyle::unpolish(QWidget *widget)
{
	if (qobject_cast<QTabBar*>(widget))
		widget->removeEventFilter(this);

	QProxyStyle::unpolish(widget);
}

// Whether a close button shows depends on where the mouse is on the bar, which the button itself gets
// no event for.
bool AppStyle::eventFilter(QObject *watched, QEvent *event)
{
	if (event->type() == QEvent::HoverMove || event->type() == QEvent::HoverLeave
		|| event->type() == QEvent::Leave)
	{
		if (QTabBar *bar = qobject_cast<QTabBar*>(watched))
		{
			for (int i = 0; i < bar->count(); ++i)
			{
				if (QWidget *button = bar->tabButton(i, QTabBar::RightSide)) button->update();
			}
		}
	}
	return QProxyStyle::eventFilter(watched, event);
}
