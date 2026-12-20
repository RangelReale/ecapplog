#pragma once

class QApplication;

namespace Platform {

// Keeps a modal dialog on top of the window it belongs to. Qt shows one as a separate window, so
// another application's window can end up between the two, and bringing the main window forward then
// leaves its dialog behind: the window ignores every click and nothing on screen says why. Making the
// dialog a child window of AppKit's keeps the pair together, also when the window is moved.
void installAttachedDialogs(QApplication &app);

}
