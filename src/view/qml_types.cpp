#include "view/qml_types.h"

#include "view/artwork_backdrop.h"
#include "view/ink_item.h"
#include "view/lights_item.h"
#include "view/pixel_heart_item.h"
#include "view/shadertoy_item.h"
#include "view/quiet_ink_item.h"
#include "view/quiet_lights_item.h"
#include "view/quiet_ring_item.h"
#include "view/record_item.h"
#include "view/renderer_support.h"
#include "view/ring_item.h"
#include "view/spectrum_glass_item.h"
#include "view/spectrum_item.h"
#include "view/spectrum_light_item.h"
#include "view/strings_item.h"

#include <QFontDatabase>
#include <QGuiApplication>
#include <QtQml>

namespace lw::view {
namespace {

// The module the view's QML imports. Named after the project rather than
// after a company, because it is not for anybody else to import.
constexpr const char* kModule = "lw.view";

}  // namespace

void registerQmlTypes() {
    // The pixel faces the LED board is lit in and the setlist's marker,
    // compiled in so that they are there wherever the view is drawn. All
    // under the SIL Open Font Licence.
    // Only where there is something to draw on: a font database needs a
    // graphical application, and a test without one registers the types too.
    if (qobject_cast<QGuiApplication*>(QCoreApplication::instance()) != nullptr) {
        QFontDatabase::addApplicationFont(QStringLiteral(":/lw/view/fonts/Jersey10-Regular.ttf"));
        QFontDatabase::addApplicationFont(QStringLiteral(":/lw/view/fonts/Micro5-Regular.ttf"));
        // The marker the setlist is written in, there on every system.
        QFontDatabase::addApplicationFont(QStringLiteral(":/lw/view/fonts/CaveatBrush-Regular.ttf"));
        // And the faces the posters, passes and signs are set in. The two
        // variable ones carry every weight in one file.
        for (const char* face : {"AbrilFatface-Regular.ttf", "ArchivoBlack-Regular.ttf", "Bungee-Regular.ttf", "Monoton-Regular.ttf", "Oswald-Variable.ttf", "PlayfairDisplay-Variable.ttf", "Shrikhand-Regular.ttf", "SpaceMono-Regular.ttf", "SpaceMono-Bold.ttf", "SpecialElite-Regular.ttf"}) {
            QFontDatabase::addApplicationFont(QStringLiteral(":/lw/view/fonts/") + QLatin1String(face));
        }
    }

    qmlRegisterType<StringsItem>(kModule, 1, 0, "LyricStrings");
    qmlRegisterType<RecordItem>(kModule, 1, 0, "VinylRecord");
    qmlRegisterType<ArtworkBackdrop>(kModule, 1, 0, "AlbumBackdrop");
    qmlRegisterType<SpectrumItem>(kModule, 1, 0, "SpectrumBars");
    qmlRegisterType<SpectrumLightItem>(kModule, 1, 0, "SpectrumLight");
    qmlRegisterType<SpectrumGlassItem>(kModule, 1, 0, "SpectrumGlass");
    qmlRegisterType<RingItem>(kModule, 1, 0, "SmokeRing");
    qmlRegisterType<QuietRingItem>(kModule, 1, 0, "QuietRing");
    qmlRegisterType<InkItem>(kModule, 1, 0, "FlowingInk");
    qmlRegisterType<QuietInkItem>(kModule, 1, 0, "QuietInk");
    qmlRegisterType<LightsItem>(kModule, 1, 0, "StageLights");
    qmlRegisterType<QuietLightsItem>(kModule, 1, 0, "QuietStageLights");
    qmlRegisterType<PixelHeartItem>(kModule, 1, 0, "PixelHeart");
    qmlRegisterType<ShadertoyItem>(kModule, 1, 0, "ShadertoyView");

    // Not a thing to draw: the one answer QML cannot work out for itself
    // about whether there are shaders of ours to run.
    qmlRegisterSingletonType<Renderer>(
        kModule, 1, 0, "Renderer", [](QQmlEngine*, QJSEngine*) -> QObject* {
            return new Renderer;
        });
}

}  // namespace lw::view
