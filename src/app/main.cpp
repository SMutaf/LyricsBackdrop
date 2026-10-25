#include <QCoreApplication>
#include <QGuiApplication>

int main(int argc, char* argv[]) {
    QGuiApplication app(argc, argv);

    QCoreApplication::setOrganizationName(QStringLiteral("lyrics-wallpaper"));
    QCoreApplication::setApplicationName(QStringLiteral("lyrics-wallpaper"));
    QCoreApplication::setApplicationVersion(QStringLiteral(LW_VERSION));

    // The composition root that creates and wires every module arrives with the
    // app layer. For now the executable only exists so the build is complete.
    return 0;
}
