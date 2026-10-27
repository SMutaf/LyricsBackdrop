// Debug tool: shows the lyrics view in an ordinary window.
//
// The view's real home is the desktop wallpaper, which takes a wallpaper host
// that does not exist yet. A plain window is the same QML with the same state
// stream behind it, so the look and the timing can be worked on now and
// checked against real music over a socket.

#include "core/enums.h"
#include "core/lyrics_document.h"
#include "platform/i_wallpaper_host.h"
#include "platform/wallpaper_host_factory.h"
#include "state/in_process_state_source.h"
#include "state/local_socket_state_server.h"
#include "state/local_socket_state_source.h"
#include "state/lyrics_state_publisher.h"
#include "style/style_migration.h"
#include "style/style_model.h"
#include "view/lyrics_view_model.h"
#include "view/theme_loader.h"

#include <QColor>
#include <QCommandLineOption>
#include <QCommandLineParser>
#include <QFileInfo>
#include <QGuiApplication>
#include <QImage>
#include <QJsonObject>
#include <QLoggingCategory>
#include <QQmlContext>
#include <QQuickItem>
#include <QQuickView>
#include <QRect>
#include <QString>
#include <QStringList>
#include <QTextStream>
#include <QTimer>
#include <QUrl>

#include <memory>

namespace {

QTextStream& out() {
    static QTextStream stream(stdout);
    return stream;
}

// A song that does not exist, so the view can be worked on with nothing
// playing. The words are placeholders on purpose.
const lw::core::LyricsDocument& demoDocument() {
    static const lw::core::LyricsDocument document = lw::core::LyricsDocument::synced({
        {0, QStringLiteral("First line of the placeholder song")},
        {2000, QStringLiteral("Second line, a little longer than the first one")},
        {4000, QStringLiteral("Third line")},
        {6000, QString{}},
        {8000, QStringLiteral("Fifth line, after a pause")},
        {10000, QStringLiteral("Sixth line")},
        {12000,
         QStringLiteral("Seventh line, which is long enough that it may well have to "
                        "wrap onto a second row on a narrow window")},
        {14000, QStringLiteral("Eighth line")},
        {16000, QStringLiteral("Ninth line")},
        {18000, QStringLiteral("Tenth and last line")},
    });
    return document;
}

}  // namespace

int main(int argc, char* argv[]) {
    QGuiApplication app(argc, argv);
    QCoreApplication::setOrganizationName(QStringLiteral("lyrics-wallpaper"));
    QCoreApplication::setApplicationName(QStringLiteral("lyrics-wallpaper"));
    QCoreApplication::setApplicationVersion(QStringLiteral(LW_VERSION));

    QCommandLineParser parser;
    parser.setApplicationDescription(
        QStringLiteral("Shows the lyrics view in a window, driven either by a demo song or by "
                       "a running application."));
    parser.addHelpOption();
    parser.addVersionOption();

    const QCommandLineOption socketOption(
        QStringLiteral("socket"),
        QStringLiteral("Follow a running application over this socket, as the wallpaper plugin "
                       "does. Without it a placeholder song plays on a loop."),
        QStringLiteral("name"),
        lw::state::LocalSocketStateServer::defaultSocketName());
    const QCommandLineOption wallpaperOption(
        QStringLiteral("wallpaper"),
        QStringLiteral("Image to draw underneath, standing in for the user's wallpaper."),
        QStringLiteral("path"));
    const QCommandLineOption themeOption(
        QStringLiteral("theme"),
        QStringLiteral("Theme to use: a name from the theme directories, or a path to a JSON "
                       "file."),
        QStringLiteral("name"),
        QString::fromUtf8(lw::view::ThemeLoader::kDefaultThemeName));
    const QCommandLineOption desktopOption(
        QStringLiteral("desktop"),
        QStringLiteral("Put the view on the actual desktop, behind the icons, instead of in "
                       "a window. Closing it puts the desktop back."));
    const QCommandLineOption stateOption(
        QStringLiteral("state"),
        QStringLiteral("Playback state for the placeholder song: playing, paused or stopped. "
                       "Paused and stopped are what the idle look is judged by."),
        QStringLiteral("state"),
        QStringLiteral("playing"));
    const QCommandLineOption screenshotOption(
        QStringLiteral("screenshot"),
        QStringLiteral("Save a picture of the window and exit, which is how the look is "
                       "checked without a pair of eyes on it."),
        QStringLiteral("path"));
    const QCommandLineOption screenshotDelayOption(
        QStringLiteral("screenshot-delay"),
        QStringLiteral("How long to let the song run before taking the picture."),
        QStringLiteral("ms"),
        QStringLiteral("5200"));
    const QCommandLineOption listThemesOption(
        QStringLiteral("list-themes"),
        QStringLiteral("Print the themes that can be found and exit."));

    parser.addOption(socketOption);
    parser.addOption(wallpaperOption);
    parser.addOption(themeOption);
    parser.addOption(listThemesOption);
    parser.addOption(stateOption);
    parser.addOption(desktopOption);
    parser.addOption(screenshotOption);
    parser.addOption(screenshotDelayOption);
    parser.process(app);

    const lw::view::ThemeLoader loader;
    if (parser.isSet(listThemesOption)) {
        for (const QString& name : loader.availableThemes()) {
            out() << name << Qt::endl;
        }
        return 0;
    }

    const QString themeArgument = parser.value(themeOption);
    const QJsonObject themeJson = QFileInfo(themeArgument).isFile()
                                      ? lw::view::ThemeLoader::loadFromFile(themeArgument)
                                      : loader.loadByName(themeArgument);
    if (themeJson.isEmpty()) {
        out() << QStringLiteral("Could not read the theme \"%1\"; using the built-in defaults.")
                     .arg(themeArgument)
              << Qt::endl;
    }

    // Either the state of a running application, or a placeholder song driven
    // from here. The view cannot tell the difference, which is the point.
    lw::state::LyricsStatePublisher publisher;
    std::unique_ptr<lw::state::ILyricsStateSource> source;
    std::unique_ptr<QTimer> demoTimer;

    const bool followApplication = parser.isSet(socketOption);
    if (followApplication) {
        auto socketSource = std::make_unique<lw::state::LocalSocketStateSource>();
        socketSource->start(parser.value(socketOption));
        out() << QStringLiteral("Following \"%1\".").arg(parser.value(socketOption)) << Qt::endl;
        source = std::move(socketSource);
    } else {
        source = std::make_unique<lw::state::InProcessStateSource>(publisher);
    }

    lw::view::LyricsViewModel model(*source);
    if (!themeJson.isEmpty()) {
        // Read whichever shape the file is in, so a theme written before the
        // style document can still be looked at.
        model.style()->setDocument(lw::style::readStyleOrLegacy(themeJson));
    }
    if (parser.isSet(wallpaperOption)) {
        model.setWallpaperUrl(
            QUrl::fromLocalFile(QFileInfo(parser.value(wallpaperOption)).absoluteFilePath()));
    }

    if (!followApplication) {
        lw::core::TrackInfo track;
        track.title = QStringLiteral("Placeholder Song");
        track.artist = QStringLiteral("Placeholder Artist");
        track.durationMs = 20000;

        publisher.beginTrack(track);
        publisher.setLyrics(demoDocument());
        const QString stateName = parser.value(stateOption);
        publisher.setPlaybackState(stateName == QStringLiteral("paused")
                                       ? lw::core::PlaybackState::Paused
                                       : (stateName == QStringLiteral("stopped")
                                              ? lw::core::PlaybackState::Stopped
                                              : lw::core::PlaybackState::Playing));
        publisher.setStatus(QStringLiteral("Showing a placeholder song"), {QStringLiteral("demo")});

        // One step every two seconds, which is close enough to a real song to
        // judge the scroll by eye.
        demoTimer = std::make_unique<QTimer>();
        demoTimer->setInterval(2000);
        QObject::connect(demoTimer.get(), &QTimer::timeout, &app, [&publisher] {
            const int next = publisher.state().activeLineIndex + 1;
            publisher.setActiveLineIndex(next >= demoDocument().lines().size() ? -1 : next);
        });
        demoTimer->start();
    }

    // On the desktop the view is scenery rather than a window: no frame, no
    // title, and nothing the user can drag.
    const bool onDesktop = parser.isSet(desktopOption);

    QQuickView window;
    window.setTitle(QStringLiteral("lyrics-wallpaper view preview"));
    window.setResizeMode(QQuickView::SizeRootObjectToView);
    window.setColor(onDesktop ? QColor(Qt::black) : QColor(0x20, 0x22, 0x28));
    window.resize(1280, 720);
    if (onDesktop) {
        window.setFlags(Qt::FramelessWindowHint);
    }

    // The view declares its data source as a required property, so it has to
    // be in place before the component is built rather than assigned after.
    window.setInitialProperties({{QStringLiteral("lyrics"), QVariant::fromValue(&model)}});
    window.setSource(QUrl(QStringLiteral("qrc:/lw/view/LyricsView.qml")));

    if (window.status() == QQuickView::Error || window.rootObject() == nullptr) {
        out() << QStringLiteral("The view could not be loaded.") << Qt::endl;
        return 1;
    }

    window.show();

    std::unique_ptr<lw::platform::IWallpaperHost> wallpaperHost;
    if (onDesktop) {
        wallpaperHost = lw::platform::createWallpaperHost();
        if (!wallpaperHost) {
            out() << QStringLiteral("This platform does not place the view itself.") << Qt::endl;
            return 1;
        }

        // The view draws the wallpaper itself, because it is sitting where
        // the wallpaper would otherwise have been drawn.
        const auto followWallpaper = [&model, &wallpaperHost] {
            model.setWallpaperUrl(wallpaperHost->wallpaperImageUrl());
            model.setDesktopColor(wallpaperHost->desktopColor());
        };
        followWallpaper();
        QObject::connect(wallpaperHost.get(),
                         &lw::platform::IWallpaperHost::wallpaperChanged,
                         &app,
                         followWallpaper);

        publisher.setDesktopVisible(wallpaperHost->isDesktopVisible());
        QObject::connect(wallpaperHost.get(),
                         &lw::platform::IWallpaperHost::desktopVisibleChanged,
                         &app,
                         [&publisher](bool visible) { publisher.setDesktopVisible(visible); });

        const QRect geometry = wallpaperHost->targetGeometry();
        window.setGeometry(geometry);

        if (!wallpaperHost->attach(&window)) {
            out() << QStringLiteral("Could not place the view on the desktop:") << Qt::endl
                  << wallpaperHost->diagnostics() << Qt::endl;
            return 1;
        }

        out() << wallpaperHost->diagnostics() << Qt::endl;
    }

    if (parser.isSet(screenshotOption)) {
        const QString path = parser.value(screenshotOption);
        const int delayMs = parser.value(screenshotDelayOption).toInt();

        QTimer::singleShot(delayMs, &app, [&window, path] {
            // grabWindow renders the scene as it stands, which is exactly
            // what is on screen rather than a second guess at it.
            const QImage shot = window.grabWindow();
            if (shot.isNull() || !shot.save(path)) {
                out() << QStringLiteral("Could not save %1.").arg(path) << Qt::endl;
                QCoreApplication::exit(1);
                return;
            }
            out() << QStringLiteral("Saved %1 (%2x%3).")
                         .arg(path)
                         .arg(shot.width())
                         .arg(shot.height())
                  << Qt::endl;
            QCoreApplication::quit();
        });
    }

    out() << QStringLiteral("Style \"%1\". Close the window or press Ctrl+C to quit.")
                 .arg(model.style()->name())
          << Qt::endl;

    return QGuiApplication::exec();
}
