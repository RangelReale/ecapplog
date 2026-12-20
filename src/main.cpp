#include "MainWindow.h"
#include "AppInfo.h"
#include "platform/Platform.h"

#include <QApplication>

int main(int argc, char *argv[])
{
	QApplication app(argc, argv);
	app.setOrganizationName("RangelReale");
	app.setOrganizationDomain("rangelreale.com");
	app.setApplicationName("ECAppLog");
	// Not needed by the About box, which reads the macro directly, but without this
	// applicationVersion() is empty everywhere except macOS, where Qt happens to seed it from the
	// bundle's CFBundleVersion.
	app.setApplicationVersion(ECAPPLOG_VERSION);
	// The font size is owned by MainWindow (see MainWindow::applyFontSize): it has to be applied
	// after the style is set below and once widgets exist, neither of which is true here.
	Platform::setupApplication(app);
	MainWindow mainwindow;
	mainwindow.show();

	return app.exec();
}
