#include "app/app_icon.h"
#include "app/application.h"
#include "app/logging.h"
#include "app/single_instance.h"
#include "platform/i_autostart.h"

#include <QApplication>
#include <QCommandLineOption>
#include <QCommandLineParser>
#include <QLoggingCategory>
#include <QQuickStyle>

int main(int argc, char* argv[]) {
    // QApplication rather than QGuiApplication: the tray icon and its menu
    // come from the widgets module, and there is no other way to one.
    QApplication app(argc, argv);

    // For the colour picker, the one window here that is Qt's own: it looks
    // like Windows 11's. Whether it is light or dark goes with the settings.
    QQuickStyle::setStyle(QStringLiteral("FluentWinUI3"));
    QCoreApplication::setApplicationName(QStringLiteral("LyricsBackdrop"));
    QCoreApplication::setApplicationVersion(QStringLiteral(LW_VERSION));

    // The tray is the whole interface, so closing the settings window is not
    // closing the application.
    QApplication::setQuitOnLastWindowClosed(false);
    QApplication::setWindowIcon(lw::app::appIcon());

    QCommandLineParser parser;
    parser.setApplicationDescription(
        QStringLiteral("Shows time-synced lyrics on your desktop wallpaper."));
    parser.addHelpOption();
    parser.addVersionOption();

    const QCommandLineOption verboseOption(
        QStringLiteral("verbose"), QStringLiteral("Log everything, including each request made."));
    parser.addOption(verboseOption);

    const QCommandLineOption quitOption(
        QStringLiteral("quit"),
        QStringLiteral("Ask the copy that is running to quit, and wait until it has."));
    parser.addOption(quitOption);

    const QCommandLineOption backgroundOption(
        QString::fromLatin1(lw::platform::kBackgroundOption),
        QStringLiteral("Start without opening the window, as at login."));
    parser.addOption(backgroundOption);
    parser.process(app);

    if (parser.isSet(quitOption)) {
        return lw::app::SingleInstance::askToQuit(lw::app::SingleInstance::defaultName()) ? 0 : 1;
    }

    // Started before anything else, so that whatever goes wrong during
    // startup is in the file rather than only on a console nobody saw.
    lw::app::Logging::start(lw::app::Logging::defaultPath());

    if (parser.isSet(verboseOption)) {
        QLoggingCategory::setFilterRules(QStringLiteral("lw.*=true"));
    } else {
        QLoggingCategory::setFilterRules(QStringLiteral("lw.*.debug=false"));
    }

    lw::app::Application application;
    if (!application.start()) {
        // Another copy is running and has been asked to show its settings,
        // which is what starting a second one should do.
        return 0;
    }

    // Somebody who starts it wants to see it. At login nobody asked.
    if (!parser.isSet(backgroundOption)) {
        application.openWindow();
    }

    const int code = QApplication::exec();
    lw::app::Logging::stop();
    return code;
}
