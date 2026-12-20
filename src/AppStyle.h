//
// AppStyle.h
//

#pragma once

#include <QProxyStyle>

// The style of the Mac layout: the platform's own, with quiet tabs and tool buttons.
//
// Qt's macOS style centres the tabs of a bar and gives them the shape of a segmented control, which
// suits the three pages of a preferences window and not a strip of dozens of log categories. Here a
// tab is a rounded shape that starts at the left, filled with the selection colour when it is the
// current one and faintly when the mouse is over it. Everything else - menus, dialogs, push buttons,
// scroll bars - stays the platform's, which is the point of not using Fusion.
//
// Nothing in here is specific to macOS, so it compiles everywhere and every pull request checks it;
// Platform_macos.cpp is what installs it.
class AppStyle : public QProxyStyle
{
	Q_OBJECT
public:
	void drawComplexControl(ComplexControl control, const QStyleOptionComplex *option,
		QPainter *painter, const QWidget *widget = nullptr) const override;
	void drawControl(ControlElement element, const QStyleOption *option, QPainter *painter,
		const QWidget *widget = nullptr) const override;
	void drawPrimitive(PrimitiveElement element, const QStyleOption *option, QPainter *painter,
		const QWidget *widget = nullptr) const override;
	QSize sizeFromContents(ContentsType type, const QStyleOption *option, const QSize &size,
		const QWidget *widget) const override;
	int pixelMetric(PixelMetric metric, const QStyleOption *option = nullptr,
		const QWidget *widget = nullptr) const override;
	int styleHint(StyleHint hint, const QStyleOption *option = nullptr,
		const QWidget *widget = nullptr, QStyleHintReturn *returnData = nullptr) const override;

	using QProxyStyle::polish;
	using QProxyStyle::unpolish;
	void polish(QWidget *widget) override;
	void unpolish(QWidget *widget) override;

protected:
	bool eventFilter(QObject *watched, QEvent *event) override;
};
