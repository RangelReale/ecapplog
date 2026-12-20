//
// UpdateNotifier.h
//

#pragma once

#include <shared/update_check.h>

#include <QObject>
#include <QPointer>
#include <QTimer>

class QMessageBox;
class QWidget;

// Tells the user when a newer ECAppLog is out, from the update.json that each release attaches. It
// never downloads anything itself. The rules (once a day, what is newer, which file fits this system)
// are shared::update_check, from personal-ai-shared; what is here is the settings and the notice.
//
// Off until the user turns it on: this is a tool that listens on localhost, and it should not be the
// one to contact a server unasked. A manual check is the user asking, so it works either way.
class UpdateNotifier : public QObject
{
	Q_OBJECT
public:
	// The notices belong to window.
	explicit UpdateNotifier(QWidget *window);

	// Begins the automatic checks, which do nothing for as long as they are disabled.
	void start();

	static bool isEnabled();
	void setEnabled(bool enabled);

	void checkNow();
private:
	void check(shared::update_check::Trigger trigger);
	void onFinished(const shared::update_check::Result &result);
	void showUpdate(const shared::update_check::Update &update, bool manual);

	QWidget *_window;
	shared::update_check::Checker *_checker;
	QTimer _timer;
	shared::update_check::Trigger _trigger;	// of the check that is running
	bool _manualWaiting;
	QPointer<QMessageBox> _notice;
	QString _noticeVersion;
};
