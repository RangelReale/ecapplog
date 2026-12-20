//
// LineIcon.h
//

#pragma once

#include <QIcon>

// Icons of the toolbar, drawn in the text colour of the moment. Drawn rather than loaded because a
// picture has one colour: these follow the system when it goes from light to dark while the
// application runs, and are sharp at every scale factor.
enum class LineIcon
{
	Clear,
	Filter,
	Group,
	Highlight,
	Pause,
	Search,
	Window
};

QIcon lineIcon(LineIcon icon);
