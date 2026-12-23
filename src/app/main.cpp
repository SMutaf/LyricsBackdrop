#include "app/app_icon.h"
#include "app/application.h"
#include "app/logging.h"
#include "app/single_instance.h"

#include <QApplication>
#include <QCommandLineOption>
#include <QCommandLineParser>
#include <QLoggingCategory>
#include <QQuickStyle>
#include <QStyleHints>

int main(int argc, char* argv[]) {
    // QApplication rather than QGuiApplication: the tray icon and its menu
    // come from the widgets module, and there is no other way to one.
    QApplication app(argc, argv);

    // The settings window's controls are Windows 11's own, in the dark: the
    // editor's own drawing is in the same tones, and a light window would be
    // a lamp beside a wallpaper.
    QQuickStyle::setStyle(QStringLiteral("FluentWinUI3"));
    QGuiApplication::styleHints()->setColorScheme(Qt::ColorScheme::Dark);
    QCoreApplication::setOrganizationName(QStringLiteral("lyrics-wallpaper"));
    QCoreApplication::setApplicationName(QStringLiteral("lyrics-wallpaper"));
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
    parser.process(app);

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

    const int code = QApplication::exec();
    lw::app::Logging::stop();
    return code;
}
