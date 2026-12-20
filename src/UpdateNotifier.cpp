//
// UpdateNotifier.cpp
//

#include "UpdateNotifier.h"
#include "AppInfo.h"

#include <QDesktopServices>
#include <QDir>
#include <QMessageBox>
#include <QPushButton>
#include <QSettings>
#include <QTextBlock>
#include <QTextDocument>
#include <QTextList>

#include <chrono>
#include <utility>

namespace uc = shared::update_check;

namespace {

// Late enough to stay out of the way of the window appearing.
constexpr auto START_DELAY = std::chrono::seconds(10);
// How often to ask whether a check is due, for an application that is left open for days. The checker
// is what keeps it to one a day.
constexpr auto RECHECK_INTERVAL = std::chrono::hours(1);

const char *const SETTING_ENABLED = "update_check";
const char *const SETTING_LAST_CHECK = "update_last_check";
const char *const SETTING_SKIPPED = "update_skipped_version";

// ECAPPLOG_UPDATE_URL replaces the address, so that the notice can be tried without a release. It
// takes a URL or the path of a manifest file.
QUrl manifestUrl()
{
	const QString replacement = qEnvironmentVariable("ECAPPLOG_UPDATE_URL");
	if (!replacement.isEmpty())
		return QUrl::fromUserInput(replacement, QDir::currentPath(), QUrl::AssumeLocalFile);
	return uc::manifestUrl(u"RangelReale", u"ecapplog");
}

// The notes are Markdown, and the box's details are plain text. QTextDocument::toPlainText would do
// but for the lists, which it leaves without a mark.
QString plainNotes(const QString &markdown)
{
	QTextDocument document;
	document.setMarkdown(markdown);

	QStringList lines;
	for (QTextBlock block = document.begin(); block.isValid(); block = block.next())
	{
		const bool heading = block.blockFormat().headingLevel() > 0;
		if (heading && !lines.isEmpty()) lines << QString();
		lines << (block.textList() ? QStringLiteral("- ") : QString()) + block.text();
	}
	return lines.join('\n');
}

}

UpdateNotifier::UpdateNotifier(QWidget *window) :
	QObject(window), _window(window), _checker(nullptr), _timer(), _trigger(uc::Trigger::Automatic),
	_manualWaiting(false), _notice(), _noticeVersion()
{
	uc::Checker::Options options;
	options.appName = QStringLiteral("ecapplog");
	options.currentVersion = QStringLiteral(ECAPPLOG_VERSION);
	options.manifestUrl = manifestUrl();
	_checker = new uc::Checker(std::move(options), this);

	connect(_checker, &uc::Checker::finished, this, &UpdateNotifier::onFinished);
	connect(&_timer, &QTimer::timeout, this, [this] { check(uc::Trigger::Automatic); });
}

void UpdateNotifier::start()
{
	_timer.start(RECHECK_INTERVAL);
	QTimer::singleShot(START_DELAY, this, [this] { check(uc::Trigger::Automatic); });
}

bool UpdateNotifier::isEnabled()
{
	return QSettings().value(SETTING_ENABLED, false).toBool();
}

void UpdateNotifier::setEnabled(bool enabled)
{
	QSettings().setValue(SETTING_ENABLED, enabled);
	if (enabled) check(uc::Trigger::Automatic);
}

void UpdateNotifier::checkNow()
{
	check(uc::Trigger::Manual);
}

void UpdateNotifier::check(uc::Trigger trigger)
{
	if (_checker->isRunning())
	{
		// The result of an automatic check cannot answer the user: it may be "not due", and it
		// leaves out a version that was skipped.
		if (trigger == uc::Trigger::Manual && _trigger != uc::Trigger::Manual) _manualWaiting = true;
		return;
	}

	QSettings settings;
	uc::State state;
	state.enabled = isEnabled();
	state.lastCheck = settings.value(SETTING_LAST_CHECK).toDateTime();
	state.skippedVersion = settings.value(SETTING_SKIPPED).toString();

	_trigger = trigger;
	_checker->check(state, trigger);
}

void UpdateNotifier::onFinished(const uc::Result &result)
{
	const bool manual = _trigger == uc::Trigger::Manual;

	if (result.outcome == uc::Result::Outcome::UpToDate || result.outcome == uc::Result::Outcome::UpdateAvailable)
		QSettings().setValue(SETTING_LAST_CHECK, result.state.lastCheck);

	if (std::exchange(_manualWaiting, false))
	{
		// Its own answer follows, so this one would only be a second notice for the same version.
		check(uc::Trigger::Manual);
		return;
	}

	if (result.outcome == uc::Result::Outcome::UpdateAvailable)
	{
		// Turned off while the answer was on its way.
		if (manual || isEnabled()) showUpdate(*result.update, manual);
		return;
	}

	// Only a check that was asked for has anything to say about finding nothing, or about failing.
	if (!manual) return;
	if (result.outcome == uc::Result::Outcome::Failed)
		QMessageBox::warning(_window, tr("Check for updates"),
			tr("Unable to check for updates: %1").arg(result.error));
	else
		QMessageBox::information(_window, tr("Check for updates"),
			tr("ECAppLog %1 is the latest version.").arg(ECAPPLOG_VERSION));
}

void UpdateNotifier::showUpdate(const uc::Update &update, bool manual)
{
	if (_notice && _noticeVersion == update.version)
	{
		// Left open since an earlier check. Nothing new to say, but the user may have lost sight of it.
		if (manual)
		{
			_notice->raise();
			_notice->activateWindow();
		}
		return;
	}
	if (_notice) _notice->close();

	// Not modal, and shown without taking the focus: an automatic check can finish while the user is
	// reading logs.
	QMessageBox *box = new QMessageBox(_window);
	box->setAttribute(Qt::WA_DeleteOnClose);
	box->setAttribute(Qt::WA_ShowWithoutActivating, !manual);
	box->setWindowModality(Qt::NonModal);
	box->setIcon(QMessageBox::Information);
	box->setWindowTitle(tr("Update available"));
	// Plain, because the version comes from the network and a message box would render it as HTML.
	box->setTextFormat(Qt::PlainText);
	box->setText(tr("ECAppLog %1 is available. You have %2.").arg(update.version, ECAPPLOG_VERSION));
	if (!update.notes.isEmpty()) box->setDetailedText(plainNotes(update.notes));

	// Without a file for this system, the page of the release is where to look for one.
	QPushButton *open = box->addButton(update.asset ? tr("&Download") : tr("&Open release page"),
		QMessageBox::AcceptRole);
	QPushButton *skip = box->addButton(tr("&Skip this version"), QMessageBox::DestructiveRole);
	QPushButton *later = box->addButton(tr("&Later"), QMessageBox::RejectRole);
	box->setDefaultButton(open);
	box->setEscapeButton(later);

	const QUrl url = update.asset ? update.asset->url : update.url;
	const QString version = update.version;
	connect(box, &QMessageBox::buttonClicked, this, [open, skip, url, version](QAbstractButton *button) {
		if (button == open) QDesktopServices::openUrl(url);
		else if (button == skip) QSettings().setValue(SETTING_SKIPPED, version);
	});

	_notice = box;
	_noticeVersion = version;
	box->show();
}
