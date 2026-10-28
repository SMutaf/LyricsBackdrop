#pragma once

namespace lw::view {

// Registers the view's own QML types.
//
// There is one, and it is the thing that draws the strings: everything else
// the view shows is a QML file and needs no registering. Whoever builds a
// QML engine that loads the view calls this first, which is the application
// on this desktop and the plugin on the other.
//
// Calling it twice is harmless.
void registerQmlTypes();

}  // namespace lw::view
