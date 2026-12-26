#include "view/qml_types.h"

#include "view/dust_item.h"
#include "view/fish_item.h"
#include "view/ink_item.h"
#include "view/pixel_heart_item.h"
#include "view/pixel_ratio.h"
#include "view/shadertoy_item.h"
#include "view/quiet_ink_item.h"
#include "view/renderer_support.h"
#include "view/spectrum_glass_item.h"
#include "view/spectrum_item.h"
#include "view/spectrum_light_item.h"
#include "view/statue_item.h"
#include "view/word_dust_item.h"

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
    // The pixel faces the LED board is lit in and a marker's hand,
    // compiled in so that they are there wherever the view is drawn. All
    // under the SIL Open Font Licence.
    // Only where there is something to draw on: a font database needs a
    // graphical application, and a test without one registers the types too.
    if (qobject_cast<QGuiApplication*>(QCoreApplication::instance()) != nullptr) {
        QFontDatabase::addApplicationFont(QStringLiteral(":/lw/view/fonts/Jersey10-Regular.ttf"));
        QFontDatabase::addApplicationFont(QStringLiteral(":/lw/view/fonts/Micro5-Regular.ttf"));
        // A marker's hand, there on every system.
        QFontDatabase::addApplicationFont(QStringLiteral(":/lw/view/fonts/CaveatBrush-Regular.ttf"));
        // And the faces the posters and signs are set in. The two
        // variable ones carry every weight in one file.
        for (const char* face : {"AbrilFatface-Regular.ttf", "ArchivoBlack-Regular.ttf", "Bungee-Regular.ttf", "Monoton-Regular.ttf", "Oswald-Variable.ttf", "PlayfairDisplay-Variable.ttf", "Shrikhand-Regular.ttf", "SpaceMono-Regular.ttf", "SpaceMono-Bold.ttf", "SpecialElite-Regular.ttf"}) {
            QFontDatabase::addApplicationFont(QStringLiteral(":/lw/view/fonts/") + QLatin1String(face));
        }
    }

    qmlRegisterType<SpectrumItem>(kModule, 1, 0, "SpectrumBars");
    qmlRegisterType<SpectrumLightItem>(kModule, 1, 0, "SpectrumLight");
    qmlRegisterType<SpectrumGlassItem>(kModule, 1, 0, "SpectrumGlass");
    qmlRegisterType<InkItem>(kModule, 1, 0, "FlowingInk");
    qmlRegisterType<QuietInkItem>(kModule, 1, 0, "QuietInk");
    qmlRegisterType<PixelHeartItem>(kModule, 1, 0, "PixelHeart");
    qmlRegisterType<ShadertoyItem>(kModule, 1, 0, "ShadertoyView");
    qmlRegisterType<DustItem>(kModule, 1, 0, "BlownDust");
    qmlRegisterType<FishItem>(kModule, 1, 0, "SwimmingFish");
    qmlRegisterType<StatueItem>(kModule, 1, 0, "LeafStatue");
    qmlRegisterType<WordDustItem>(kModule, 1, 0, "WordDust");

    qmlRegisterUncreatableType<PixelRatio>(
        kModule, 1, 0, "Pixels", QStringLiteral("Pixels is only read, as Pixels.ratio"));

    // Not a thing to draw: the one answer QML cannot work out for itself
    // about whether there are shaders of ours to run.
    qmlRegisterSingletonType<Renderer>(
        kModule, 1, 0, "Renderer", [](QQmlEngine*, QJSEngine*) -> QObject* {
            return new Renderer;
        });
}

}  // namespace lw::view
