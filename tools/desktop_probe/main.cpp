// Debug tool: reports what the wallpaper host finds, without changing
// anything.
//
// Attaching to the desktop is the one part of this application that depends
// on how a particular Windows build happens to arrange its shell. When it
// goes wrong on someone's machine, this is the first thing to run: it says
// which arrangement was found, where the wallpaper is, and whether anything
// is covering the screen, and it leaves the desktop exactly as it was.

#include "platform/i_wallpaper_host.h"
#include "platform/wallpaper_host_factory.h"
#include "platform/windows/desktop_hierarchy.h"

#include <QCommandLineOption>
#include <QCommandLineParser>
#include <QGuiApplication>
#include <QLoggingCategory>
#include <QScreen>
#include <QString>
#include <QStringList>
#include <QTextStream>
#include <QTimer>

#include <memory>

namespace {

QTextStream& out() {
    static QTextStream stream(stdout);
    return stream;
}

void describeScreens() {
    const QScreen* primary = QGuiApplication::primaryScreen();

    out() << QStringLiteral("screens:") << Qt::endl;
    const QList<QScreen*> screens = QGuiApplication::screens();
    for (const QScreen* screen : screens) {
        out() << QStringLiteral("  %1%2  %3x%4 at %5,%6  scale %7")
                     .arg(screen->name())
                     .arg(screen == primary ? QStringLiteral(" (primary)") : QString{})
                     .arg(screen->geometry().width())
                     .arg(screen->geometry().height())
                     .arg(screen->geometry().x())
                     .arg(screen->geometry().y())
                     .arg(screen->devicePixelRatio())
              << Qt::endl;
    }
}

}  // namespace

int main(int argc, char* argv[]) {
    QGuiApplication app(argc, argv);
    QCoreApplication::setOrganizationName(QStringLiteral("lyrics-wallpaper"));
    QCoreApplication::setApplicationName(QStringLiteral("lyrics-wallpaper"));
    QCoreApplication::setApplicationVersion(QStringLiteral(LW_VERSION));

    QCommandLineParser parser;
    parser.setApplicationDescription(
        QStringLiteral("Reports how the desktop is arranged and what the wallpaper host can "
                       "see. Changes nothing."));
    parser.addHelpOption();
    parser.addVersionOption();

    const QCommandLineOption watchOption(
        QStringLiteral("watch"),
        QStringLiteral("Keep running and report wallpaper changes, Explorer restarts and "
                       "anything covering the screen as they happen."));
    const QCommandLineOption dumpOption(
        QStringLiteral("dump"),
        QStringLiteral("Print the shell's windows as they actually are, which is what to send "
                       "when attaching does not work on a machine."));
    const QCommandLineOption verboseOption(
        QStringLiteral("verbose"),
        QStringLiteral("Also print the platform code's own diagnostics."));

    parser.addOption(watchOption);
    parser.addOption(dumpOption);
    parser.addOption(verboseOption);
    parser.process(app);

    if (parser.isSet(verboseOption)) {
        QLoggingCategory::setFilterRules(QStringLiteral("lw.platform.*=true"));
    }

    const std::unique_ptr<lw::platform::IWallpaperHost> host = lw::platform::createWallpaperHost();
    if (!host) {
        out() << QStringLiteral("This platform does not place the view itself; the desktop "
                                "shell loads it as a plugin instead.")
              << Qt::endl;
        return 1;
    }

    describeScreens();

    // Detection on its own, which is what the host would do when attaching.
    // It asks Explorer to split the desktop, which is the same request any
    // wallpaper application makes and which changes nothing visible.
    const lw::platform::DesktopHost desktop = lw::platform::findDesktopHost();
    out() << Qt::endl
          << QStringLiteral("desktop layout found: %1")
                 .arg(lw::platform::describeLayout(desktop.layout))
          << Qt::endl
          << QStringLiteral("attachable: %1")
                 .arg(desktop.isValid() ? QStringLiteral("yes") : QStringLiteral("no"))
          << Qt::endl;

    out() << Qt::endl << host->diagnostics() << Qt::endl;

    if (parser.isSet(dumpOption)) {
        out() << Qt::endl << lw::platform::describeDesktopHierarchy() << Qt::endl;
    }

    if (!parser.isSet(watchOption)) {
        return 0;
    }

    out() << Qt::endl
          << QStringLiteral("Watching. Change your wallpaper, open something full screen, or "
                            "restart Explorer. Press Ctrl+C to quit.")
          << Qt::endl;

    QObject::connect(host.get(), &lw::platform::IWallpaperHost::wallpaperChanged, &app, [&host] {
        out() << QStringLiteral("wallpaper is now %1")
                     .arg(host->wallpaperImageUrl().isEmpty()
                              ? QStringLiteral("a plain colour")
                              : host->wallpaperImageUrl().toLocalFile())
              << Qt::endl;
    });

    QObject::connect(
        host.get(), &lw::platform::IWallpaperHost::desktopVisibleChanged, &app, [](bool visible) {
            out() << QStringLiteral("desktop visible: %1")
                         .arg(visible ? QStringLiteral("yes")
                                      : QStringLiteral("no, something covers it"))
                  << Qt::endl;
        });

    return QGuiApplication::exec();
}
