#include "app/app_icon.h"
#include "sample_cover.h"
#include "style/album_accent.h"

#include <QBuffer>
#include <QByteArray>
#include <QColor>
#include <QDataStream>
#include <QDir>
#include <QFile>
#include <QGuiApplication>
#include <QImage>
#include <QImageWriter>
#include <QList>
#include <QRect>
#include <QString>
#include <QTextStream>

// Writes the files made of the application's mark, from the one place that
// draws it: the icon Windows reads out of the program, a large picture and a
// drawing of it for anywhere else. And the cover of the settings window's own
// sample song. Run from the root of the source tree, and again after changing
// src/app/app_icon.cpp or sample_cover.cpp.
//
//   icon-maker

namespace {

[[nodiscard]] bool write(const QString& path, const QByteArray& bytes) {
    QFile file(path);
    return file.open(QIODevice::WriteOnly) && file.write(bytes) == bytes.size();
}

// An icon file: a list of the sizes, and a PNG for each.
[[nodiscard]] QByteArray iconFile() {
    QList<QByteArray> pictures;
    const QList<int> sizes = lw::app::appIconSizes();
    for (const int size : sizes) {
        QByteArray png;
        QBuffer buffer(&png);
        if (!lw::app::drawnAppIcon(size).save(&buffer, "PNG")) {
            return {};
        }
        pictures.append(png);
    }

    constexpr quint32 kHeader = 6;
    constexpr quint32 kEntry = 16;
    QByteArray file;
    QDataStream out(&file, QIODevice::WriteOnly);
    out.setByteOrder(QDataStream::LittleEndian);
    out << quint16(0) << quint16(1) << static_cast<quint16>(sizes.size());

    quint32 at = kHeader + kEntry * static_cast<quint32>(sizes.size());
    for (qsizetype each = 0; each < sizes.size(); ++each) {
        // 256 is written as nought: there is one byte for it.
        const auto side = static_cast<quint8>(sizes.at(each) % 256);
        const auto length = static_cast<quint32>(pictures.at(each).size());
        out << side << side << quint8(0) << quint8(0) << quint16(1) << quint16(32) << length << at;
        at += length;
    }
    for (const QByteArray& picture : pictures) {
        out.writeRawData(picture.constData(), static_cast<int>(picture.size()));
    }
    return file;
}

// The same at any size, for a page or a drawing program.
[[nodiscard]] QByteArray drawing() {
    constexpr int kSize = 1024;
    const QImage image = lw::app::drawnAppIcon(kSize);

    QString svg = QStringLiteral("<svg xmlns=\"http://www.w3.org/2000/svg\" viewBox=\"0 0 %1 %1\">\n"
                                 "  <rect width=\"%1\" height=\"%1\" rx=\"%2\" fill=\"%3\"/>\n")
                      .arg(kSize)
                      .arg(kSize * 0.2)
                      .arg(image.pixelColor(kSize / 2, 8).name());
    for (const QRect& line : lw::app::appIconLines(kSize)) {
        svg += QStringLiteral("  <rect x=\"%1\" y=\"%2\" width=\"%3\" height=\"%4\" rx=\"%5\" fill=\"%6\"/>\n")
                   .arg(line.x())
                   .arg(line.y())
                   .arg(line.width())
                   .arg(line.height())
                   .arg(line.height() / 2)
                   .arg(image.pixelColor(line.center()).name());
    }
    return (svg + QStringLiteral("</svg>\n")).toUtf8();
}

}  // namespace

int main(int argc, char* argv[]) {
    qputenv("QT_QPA_PLATFORM", "offscreen");
    const QGuiApplication app(argc, argv);
    QTextStream out(stdout);

    const QDir icons(QStringLiteral("src/app/icon"));
    if (!QFile::exists(QStringLiteral("src/app/app_icon.cpp")) || !QDir().mkpath(icons.path())) {
        out << "run this from the root of the source tree\n";
        return 1;
    }

    // Written without the thinning of colour that suits a photograph and
    // leaves a fringe on a straight edge.
    const QImage cover = drawnSampleCover(1000);
    QImageWriter jpeg(QStringLiteral("src/app/previews/sample-cover.jpg"));
    jpeg.setQuality(97);

    const bool written = write(icons.filePath(QStringLiteral("lyrics-wallpaper.ico")), iconFile())
                         && write(icons.filePath(QStringLiteral("lyrics-wallpaper.svg")), drawing())
                         && lw::app::drawnAppIcon(1024).save(
                             icons.filePath(QStringLiteral("lyrics-wallpaper.png")))
                         && jpeg.write(cover);
    if (!written) {
        out << "could not write the files\n";
        return 1;
    }

    // For screen_sample.js, which says them rather than reading them.
    out << "the sample cover's colours:";
    for (const QColor& colour : lw::style::paletteFromArtwork(
             cover.scaled(128, 128, Qt::KeepAspectRatio, Qt::SmoothTransformation))) {
        out << ' ' << colour.name();
    }
    out << '\n';
    return 0;
}
