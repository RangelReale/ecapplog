//
// ToolBar.h
//

#pragma once

#include <QList>
#include <QToolBar>

class QLineEdit;

// The toolbar of the Mac layout, which sits in the title bar: actions at either end and, between them,
// a field that opens Find. It holds actions of the menus, so a checked one is checked in both places.
class ToolBar : public QToolBar
{
	Q_OBJECT
public:
	ToolBar(const QList<QAction*> &left, QAction *find, const QList<QAction*> &right,
		QWidget *parent = nullptr);

protected:
	bool eventFilter(QObject *watched, QEvent *event) override;

private:
	void addSpacer();

	QAction *_find;
	QLineEdit *_findField;
};
