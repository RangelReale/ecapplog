#include "LineIcon.h"

#include <QGuiApplication>
#include <QIconEngine>
#include <QPainter>
#include <QPalette>
#include <QPixmap>

namespace {

// Every icon is drawn on a 16 by 16 grid, whatever the size asked for.
const qreal GRID = 16.0;

class LineIconEngine : public QIconEngine
{
public:
	explicit LineIconEngine(LineIcon icon) : _icon(icon) {}

	QIconEngine *clone() const override { return new LineIconEngine(_icon); }
	QString key() const override { return QStringLiteral("ecapplog.line"); }
	bool isNull() override { return false; }

	void paint(QPainter *painter, const QRect &rect, QIcon::Mode mode, QIcon::State) override
	{
		const QPalette palette = QGuiApplication::palette();
		QColor color = palette.color(QPalette::Active, QPalette::WindowText);
		if (mode == QIcon::Disabled)
			color = palette.color(QPalette::Disabled, QPalette::WindowText);
		else if (mode == QIcon::Selected)
			color = palette.color(QPalette::Active, QPalette::HighlightedText);

		painter->save();
		painter->setRenderHint(QPainter::Antialiasing);
		painter->translate(rect.topLeft());
		painter->scale(rect.width() / GRID, rect.height() / GRID);
		painter->setPen(QPen(color, 1.2, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
		painter->setBrush(Qt::NoBrush);
		draw(painter);
		painter->restore();
	}

	QPixmap pixmap(const QSize &size, QIcon::Mode mode, QIcon::State state) override
	{
		return scaledPixmap(size, mode, state, 1.0);
	}

	QPixmap scaledPixmap(const QSize &size, QIcon::Mode mode, QIcon::State state, qreal scale) override
	{
		// the size is in device independent pixels, as of Qt 6.8
		QPixmap pixmap(size * scale);
		pixmap.setDevicePixelRatio(scale);
		pixmap.fill(Qt::transparent);
		QPainter painter(&pixmap);
		paint(&painter, QRect(QPoint(), size), mode, state);
		return pixmap;
	}

private:
	void draw(QPainter *p) const
	{
		switch (_icon)
		{
		case LineIcon::Clear:		// a bin
			p->drawLine(QPointF(2.5, 4.5), QPointF(13.5, 4.5));
			p->drawPolyline(QPolygonF() << QPointF(6, 4.3) << QPointF(6, 2.5) << QPointF(10, 2.5)
				<< QPointF(10, 4.3));
			p->drawPolyline(QPolygonF() << QPointF(4, 4.7) << QPointF(4.6, 13.5) << QPointF(11.4, 13.5)
				<< QPointF(12, 4.7));
			p->drawLine(QPointF(6.7, 7), QPointF(6.9, 11));
			p->drawLine(QPointF(9.3, 7), QPointF(9.1, 11));
			break;
		case LineIcon::Filter:		// a funnel
			p->drawPolygon(QPolygonF() << QPointF(2.5, 3) << QPointF(13.5, 3) << QPointF(9.5, 8)
				<< QPointF(9.5, 13) << QPointF(6.5, 11.5) << QPointF(6.5, 8));
			break;
		case LineIcon::Group:		// sheets in a stack
			p->drawPolygon(QPolygonF() << QPointF(8, 2.5) << QPointF(13.5, 5.3) << QPointF(8, 8.1)
				<< QPointF(2.5, 5.3));
			p->drawPolyline(QPolygonF() << QPointF(2.5, 8.1) << QPointF(8, 10.9) << QPointF(13.5, 8.1));
			p->drawPolyline(QPolygonF() << QPointF(2.5, 10.9) << QPointF(8, 13.7) << QPointF(13.5, 10.9));
			break;
		case LineIcon::Highlight:	// a marker and the line it leaves
			p->drawPolygon(QPolygonF() << QPointF(10.5, 2.2) << QPointF(13.5, 5.2) << QPointF(7.7, 11)
				<< QPointF(4.7, 8));
			p->drawPolyline(QPolygonF() << QPointF(4.7, 8) << QPointF(3.6, 11.9) << QPointF(7.7, 11));
			p->drawLine(QPointF(2.5, 14), QPointF(13.5, 14));
			break;
		case LineIcon::Pause:
			p->drawRoundedRect(QRectF(4, 3, 2.6, 10), 0.8, 0.8);
			p->drawRoundedRect(QRectF(9.4, 3, 2.6, 10), 0.8, 0.8);
			break;
		case LineIcon::Search:
			p->drawEllipse(QPointF(7, 7), 4.3, 4.3);
			p->drawLine(QPointF(10.2, 10.2), QPointF(13.5, 13.5));
			break;
		case LineIcon::Window:		// a window with a plus
			p->drawRoundedRect(QRectF(2, 3, 12, 10.5), 1.5, 1.5);
			p->drawLine(QPointF(2, 5.8), QPointF(14, 5.8));
			p->drawLine(QPointF(8, 7.7), QPointF(8, 11.7));
			p->drawLine(QPointF(6, 9.7), QPointF(10, 9.7));
			break;
		}
	}

	LineIcon _icon;
};

}

QIcon lineIcon(LineIcon icon)
{
	return QIcon(new LineIconEngine(icon));
}
