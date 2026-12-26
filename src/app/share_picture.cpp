#include "app/share_picture.h"

#include "app/settings.h"
#include "artwork/cover_backdrop.h"
#include "style/property_schema.h"
#include "style/style_document.h"

#include <QClipboard>
#include <QDesktopServices>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QGuiApplication>
#include <QImageReader>
#include <QLoggingCategory>
#include <QPointer>
#include <QRegularExpression>
#include <QStandardPaths>
#include <QThreadPool>

#include <algorithm>

namespace lw::app {
namespace {

Q_LOGGING_CATEGORY(logShare, "lw.app.share")

const QString kWide = QStringLiteral("wide");
const QString kSquare = QStringLiteral("square");
const QString kStory = QStringLiteral("story");
const QString kAlbum = QStringLiteral("album");
const QString kWallpaper = QStringLiteral("wallpaper");

// How many pixels the short side of each is. Twice what the places they are
// put up in show, so that they are sharp there and stay so looked at closer,
// and not so many that a file is turned away for its size.
constexpr int kLongShapePixels = 1440;
constexpr int kSquarePixels = 2160;

// A cover smaller than this is seen to be small in a picture this large: it
// is what one from a browser is after it has been enlarged.
constexpr int kSharpCover = 900;

constexpr int kBackdropSide = 1080;

[[nodiscard]] QString words() {
    return QString::fromUtf8(style::kLyricsLayerId);
}

}  // namespace

SharePicture::SharePicture(Settings& settings, QObject* parent)
    : QObject(parent), m_settings(settings),
      m_folder(QStandardPaths::writableLocation(QStandardPaths::PicturesLocation) +
               QStringLiteral("/lyrics-wallpaper")) {
    connect(&m_maker, &PictureMaker::drawn, this, [this](const QImage& picture) {
        m_picture = picture;
        ++m_turn;
        emit pictureChanged();
    });
    connect(&m_maker, &PictureMaker::failed, this, [this] {
        m_broken = true;
        m_picture = {};
        emit pictureChanged();
    });
}

SharePicture::~SharePicture() = default;

void SharePicture::take(const state::LyricsState& live,
                        const QUrl& wallpaper,
                        const QColor& desktopColor,
                        const QSize& display,
                        const QString& screen) {
    m_moment = ShareMoment(live);
    m_wallpaper = wallpaper;
    m_desktopColor = desktopColor;
    m_display = display;
    m_screen = screen;

    const style::StyleDocument look = style::StyleDocument::fromJson(live.style);
    const QString none = QStringLiteral("none");
    m_subject = !screen.isEmpty() ? QStringLiteral("screen")
                : look.value(words(), QStringLiteral("cardStyle")).toString() != none
                    ? QStringLiteral("card")
                : look.value(words(), QStringLiteral("lyricStyle")).toString() != none
                    ? QStringLiteral("words")
                    : QStringLiteral("theme");

    keepCover(live.artworkPath);
    m_moment.setCover(m_cover, live.accentColor);

    m_picture = {};
    draw();
}

void SharePicture::takeCover(const state::LyricsState& live) {
    const core::TrackInfo& track = m_moment.state().track;
    if (!hasSong() || live.track.title != track.title || live.track.artist != track.artist) {
        return;
    }
    keepCover(live.artworkPath);
    m_moment.setCover(m_cover, live.accentColor);
    draw();
}

void SharePicture::keepCover(const QString& path) {
    m_cover.clear();
    m_coverSide = 0;
    m_albumBackdrop = {};
    if (path.isEmpty() || !m_kept.isValid()) {
        return;
    }

    // A new name each time: a picture is known by its address to whoever has
    // read it before.
    const QString kept = m_kept.filePath(QStringLiteral("cover-%1").arg(++m_covers));
    if (!QFile::copy(path, kept)) {
        qCWarning(logShare) << "the cover could not be read from" << path;
        return;
    }
    m_cover = kept;

    QImageReader reader(kept);
    const QImage cover = reader.read();
    m_coverSide = std::min(cover.width(), cover.height());

    const QString ground = m_kept.filePath(QStringLiteral("ground-%1.png").arg(m_covers));
    if (artwork::coverBackdrop(cover, kBackdropSide).save(ground)) {
        m_albumBackdrop = QUrl::fromLocalFile(ground);
    }
}

void SharePicture::draw() {
    setDone({});
    m_broken = false;
    emit changed();

    if (!hasSong()) {
        emit pictureChanged();
        return;
    }

    PictureMaker::Scene scene;
    scene.state = m_moment.state();
    scene.lineStartMs = m_moment.lineStartMs();
    scene.wallpaper = m_wallpaper;
    scene.desktopColor = m_desktopColor;
    scene.screen = m_screen;
    scene.screenOptions = m_settings.screenOptions();
    scene.units = units();
    scene.ratio = static_cast<qreal>(pixels().height()) / scene.units.height();

    // The look as it is, at rest: every line where it ends up, and the song's
    // name with it, which the card says itself.
    style::StyleDocument look = style::StyleDocument::fromJson(scene.state.style);
    look.setValue(words(), QStringLiteral("durationMs"), 0);
    look.setValue(words(), QStringLiteral("fadeDurationMs"), 0);
    look.setValue(words(), QStringLiteral("showTrackLine"), true);
    if (onTheAlbum()) {
        for (const QString& id : look.layerIds()) {
            look.removeElement(id);
        }
        scene.wallpaper = m_albumBackdrop;
    }
    scene.state.style = look.toJson();

    m_maker.draw(scene);
    emit pictureChanged();
}

QString SharePicture::subject() const {
    return m_subject;
}

bool SharePicture::hasSong() const {
    return m_moment.hasSong();
}

bool SharePicture::hasLines() const {
    return m_moment.hasLines() && m_subject != QStringLiteral("theme");
}

QString SharePicture::line() const {
    return m_moment.text();
}

bool SharePicture::canGoBack() const {
    return hasLines() && m_moment.canStep(-1);
}

bool SharePicture::canGoOn() const {
    return hasLines() && m_moment.canStep(1);
}

QStringList SharePicture::shapes() {
    return {kSquare, kStory, kWide};
}

QString SharePicture::shape() const {
    return m_settings.shareShape();
}

void SharePicture::setShape(const QString& shape) {
    if (shape == m_settings.shareShape() || !shapes().contains(shape)) {
        return;
    }
    m_settings.setShareShape(shape);
    draw();
}

QSize SharePicture::pixels() const {
    if (shape() == kSquare) {
        return {kSquarePixels, kSquarePixels};
    }
    const QSize wide(kLongShapePixels * 16 / 9, kLongShapePixels);
    return shape() == kWide ? wide : wide.transposed();
}

// Laid out for a display of the picture's shape whose short side is as long
// as the one it is on: what is set in the display's pixels -- the size of the
// words, how far they keep from its edge -- then has the room it was set for.
QSize SharePicture::units() const {
    const int side = std::clamp(std::min(m_display.width(), m_display.height()), 600, 2160);
    if (shape() == kSquare) {
        return {side, side};
    }
    const QSize wide(side * 16 / 9, side);
    return shape() == kWide ? wide : wide.transposed();
}

QString SharePicture::backdrop() const {
    return m_settings.shareBackdrop();
}

void SharePicture::setBackdrop(const QString& backdrop) {
    if (backdrop == m_settings.shareBackdrop() || (backdrop != kAlbum && backdrop != kWallpaper)) {
        return;
    }
    m_settings.setShareBackdrop(backdrop);
    draw();
}

bool SharePicture::onTheAlbum() const {
    return m_subject == QStringLiteral("card") && backdrop() == kAlbum && !m_albumBackdrop.isEmpty();
}

bool SharePicture::hasSoftCover() const {
    return m_coverSide > 0 && m_coverSide < kSharpCover;
}

int SharePicture::turn() const {
    return m_picture.isNull() ? 0 : m_turn;
}

bool SharePicture::isDrawing() const {
    return m_maker.isDrawing();
}

bool SharePicture::isBroken() const {
    return m_broken;
}

QString SharePicture::done() const {
    return m_done;
}

QString SharePicture::savedAs() const {
    return m_savedAs;
}

QImage SharePicture::picture() const {
    return m_picture;
}

void SharePicture::setFolder(const QString& folder) {
    m_folder = folder;
}

QString SharePicture::fileNameFor(const QString& artist, const QString& title) {
    QString name = artist.trimmed().isEmpty() ? title : artist + QStringLiteral(" - ") + title;

    // Windows is the strictest of them: these mean something to it, and a
    // name may not end in a dot or a space.
    static const QRegularExpression taken(QStringLiteral("[<>:\"/\\\\|?*\\x00-\\x1f]+"));
    name.replace(taken, QStringLiteral(" "));
    name = name.simplified().left(100);
    while (name.endsWith(QLatin1Char('.')) || name.endsWith(QLatin1Char(' '))) {
        name.chop(1);
    }
    return name.isEmpty() ? QStringLiteral("Lyrics") : name;
}

void SharePicture::stepLine(int by) {
    if (hasLines() && m_moment.step(by)) {
        draw();
    }
}

void SharePicture::copy() {
    if (m_picture.isNull() || isDrawing()) {
        return;
    }
    QGuiApplication::clipboard()->setImage(m_picture);
    setDone(QStringLiteral("copied"));
}

void SharePicture::save() {
    if (m_picture.isNull() || isDrawing() || m_done == QStringLiteral("saving")) {
        return;
    }

    const core::TrackInfo& track = m_moment.state().track;
    const QString name = fileNameFor(track.artist, track.title);
    if (!QDir().mkpath(m_folder)) {
        qCWarning(logShare) << "there is no making the folder" << m_folder;
        setDone(QStringLiteral("unsaved"));
        return;
    }

    QString file = m_folder + QLatin1Char('/') + name + QStringLiteral(".png");
    for (int i = 2; QFileInfo::exists(file); ++i) {
        file = m_folder + QStringLiteral("/%1 (%2).png").arg(name).arg(i);
    }

    setDone(QStringLiteral("saving"));

    // Packing millions of pixels takes the better part of a second.
    const QPointer<SharePicture> self(this);
    QThreadPool::globalInstance()->start([self, file, picture = m_picture] {
        const bool saved = picture.save(file);
        QMetaObject::invokeMethod(QCoreApplication::instance(), [self, file, saved] {
            if (self == nullptr) {
                return;
            }
            if (!saved) {
                qCWarning(logShare) << "the picture could not be written to" << file;
            }
            self->setDone(saved ? QStringLiteral("saved") : QStringLiteral("unsaved"),
                          saved ? file : QString{});
        });
    });
}

void SharePicture::showSaved() const {
    const QString folder = m_savedAs.isEmpty() ? m_folder : QFileInfo(m_savedAs).absolutePath();
    QDesktopServices::openUrl(QUrl::fromLocalFile(folder));
}

void SharePicture::setDone(const QString& done, const QString& file) {
    if (done == m_done && file == m_savedAs) {
        return;
    }
    m_done = done;
    m_savedAs = file;
    emit doneChanged();
}

}  // namespace lw::app
