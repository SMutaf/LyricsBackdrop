// Bakes the Shadertoy shaders that come with the application while the
// application is built, so that choosing one of them never waits on the
// shader compiler: a fifth of a second or more, paid in the middle of a
// frame, was the stall felt when the theme changed.
//
// Each shader is wrapped exactly as the scene wraps it and baked for every
// graphics device. What comes out is written as the fingerprint of the
// wrapped source -- twenty bytes -- followed by the baked shader. At run
// time a source with the same fingerprint takes the baked one; anything
// else, a user's own file or a shader changed since, is baked as before.
//
//   lw-shadertoy-prebake <out directory> <shader.glsl>...

#include "view/shadertoy_source.h"
#include "view/theme_loader.h"

#include <QCoreApplication>
#include <QCryptographicHash>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QTextStream>

// The wrapping looks beside the user's themes only for a shader named by a
// bare file name, which nothing here does.
QString lw::view::ThemeLoader::userDirectory() {
    return {};
}

int main(int argc, char** argv) {
    QCoreApplication app(argc, argv);
    const QStringList args = QCoreApplication::arguments();
    QTextStream err(stderr);

    if (args.size() < 3) {
        err << "usage: lw-shadertoy-prebake <out directory> <shader.glsl>...\n";
        return 2;
    }

    const QDir out(args.at(1));
    if (!QDir().mkpath(out.path())) {
        err << "could not make " << out.path() << "\n";
        return 1;
    }

    for (qsizetype i = 2; i < args.size(); ++i) {
        QFile file(args.at(i));
        if (!file.open(QIODevice::ReadOnly)) {
            err << "could not read " << args.at(i) << "\n";
            return 1;
        }

        const QByteArray wrapped = lw::view::shadertoy::wrapped(
            lw::view::shadertoy::withParts(file.readAll(), QFileInfo(args.at(i)).path()));
        const lw::view::shadertoy::Baked baked =
            lw::view::shadertoy::baked(wrapped, lw::view::shadertoy::Device::Any);
        if (!baked.shader.isValid()) {
            err << args.at(i) << ": " << baked.error << "\n";
            return 1;
        }

        QFile written(out.filePath(QFileInfo(args.at(i)).completeBaseName() + QStringLiteral(".qsb")));
        if (!written.open(QIODevice::WriteOnly | QIODevice::Truncate)) {
            err << "could not write " << written.fileName() << "\n";
            return 1;
        }
        written.write(QCryptographicHash::hash(wrapped, QCryptographicHash::Sha1));
        written.write(baked.shader.serialized());
    }
    return 0;
}
