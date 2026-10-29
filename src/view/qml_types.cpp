#include "view/qml_types.h"

#include "view/artwork_backdrop.h"
#include "view/record_item.h"
#include "view/renderer_support.h"
#include "view/spectrum_item.h"
#include "view/strings_item.h"

#include <QtQml>

namespace lw::view {
namespace {

// The module the view's QML imports. Named after the project rather than
// after a company, because it is not for anybody else to import.
constexpr const char* kModule = "lw.view";

}  // namespace

void registerQmlTypes() {
    qmlRegisterType<StringsItem>(kModule, 1, 0, "LyricStrings");
    qmlRegisterType<RecordItem>(kModule, 1, 0, "VinylRecord");
    qmlRegisterType<ArtworkBackdrop>(kModule, 1, 0, "AlbumBackdrop");
    qmlRegisterType<SpectrumItem>(kModule, 1, 0, "SpectrumBars");

    // Not a thing to draw: the one answer QML cannot work out for itself
    // about whether there are shaders of ours to run.
    qmlRegisterSingletonType<Renderer>(
        kModule, 1, 0, "Renderer", [](QQmlEngine*, QJSEngine*) -> QObject* {
            return new Renderer;
        });
}

}  // namespace lw::view
