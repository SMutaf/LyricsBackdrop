// The scene, rendered on the graphics card without a window.
//
// There is no way to look at the Ink theme from a test: the suite draws
// with the software renderer, which cannot keep a float texture and so
// takes the fallback every time. And looking at it on a desktop means
// taking over somebody's desktop.
//
// So this draws it the way it is really drawn — a render control, a real
// QRhi, the same QML the application loads — into a texture nobody ever
// sees, and writes the frames out as pictures. A pretend beat drives it,
// and each step is pinned, so the same run twice gives the same frames and
// ten seconds of ink take rather less than ten seconds to make.

#include "artwork/enlarged_cover.h"
#include "audio/simulated_rhythm_source.h"
#include "core/lrc_parser.h"
#include "state/in_process_state_source.h"
#include "state/lyrics_state_publisher.h"
#include "style/album_accent.h"
#include "style/property_schema.h"
#include "style/style_document.h"
#include "test_track.h"
#include "view/lyrics_view_model.h"
#include "view/qml_types.h"
#include "view/theme_loader.h"

#include <QAnimationDriver>
#include <QCommandLineOption>
#include <QCommandLineParser>
#include <QCoreApplication>
#include <QDir>
#include <QElapsedTimer>
#include <QFile>
#include <QFileInfo>
#include <QGuiApplication>
#include <QImage>
#include <QJsonDocument>
#include <QJsonObject>
#include <QList>
#include <QQmlComponent>
#include <QQmlEngine>
#include <QQmlProperty>
#include <QQuickItem>
#include <QQuickGraphicsConfiguration>
#include <QQuickRenderControl>
#include <QQuickRenderTarget>
#include <QQuickWindow>
#include <QSize>
#include <QString>
#include <QTextStream>
#include <QThread>
#include <QVariant>

#include <algorithm>
#include <atomic>
#include <memory>
#include <rhi/qrhi.h>

namespace {

QTextStream& out() {
    static QTextStream stream(stdout);
    return stream;
}

// Everything Qt has to say, said where the rest of this says things.
//
// This is a windowed program with no window, which on Windows means it has
// no error stream to speak of either. Without this, a warning from the ink
// about a pipeline it could not build -- or anything turned on with a
// logging rule -- goes nowhere at all, and what is left to go on is a black
// picture.
void alsoSay(QtMsgType type, const QMessageLogContext& about, const QString& said) {
    Q_UNUSED(type)

    out() << (about.category != nullptr ? QString::fromUtf8(about.category) : QStringLiteral("qt"))
          << ": " << said << Qt::endl;
    out().flush();
}

// Asks for the frame to be copied back off the card. It is not there when
// this returns: the copy is one more piece of work on the list, and the
// list is not handed over until the frame is ended.
void askForTheFrame(QRhi* rhi,
                    QRhiCommandBuffer* commands,
                    QRhiTexture* texture,
                    QRhiReadbackResult* into) {
    QRhiResourceUpdateBatch* batch = rhi->nextResourceUpdateBatch();
    batch->readBackTexture(QRhiReadbackDescription(texture), into);
    commands->resourceUpdate(batch);
}

// And the frame itself, once that work has been done.
[[nodiscard]] QImage theFrame(const QRhiReadbackResult& result, const QSize& size) {
    if (result.data.size() < size.width() * size.height() * 4) {
        return {};
    }

    return QImage(reinterpret_cast<const uchar*>(result.data.constData()),
                  size.width(),
                  size.height(),
                  QImage::Format_RGBA8888)
        .copy();
}

// Every ink in the scene, found down the drawn tree rather than the object
// tree: a delegate's object parent is not the item it is drawn in, so
// asking for children the usual way finds nothing at all.
QQuickItem* findNamed(QQuickItem* item, const QString& name) {
    if (item == nullptr) {
        return nullptr;
    }
    if (item->objectName() == name) {
        return item;
    }
    for (QQuickItem* child : item->childItems()) {
        if (QQuickItem* found = findNamed(child, name)) {
            return found;
        }
    }
    return nullptr;
}

bool isText(const QQuickItem* item) {
    for (const QMetaObject* meta = item->metaObject(); meta != nullptr; meta = meta->superClass()) {
        if (qstrcmp(meta->className(), "QQuickText") == 0) {
            return true;
        }
    }
    return false;
}

// Words that run out of the box they are written in, and so are cut by it:
// across, wherever they are, and up or down where they are bright enough
// to be read, as the lines fading out at the top and the foot are meant to.
void reportOverflow(QQuickItem* box, QQuickItem* item, qreal opacity, int frame, QTextStream& out) {
    if (item == nullptr || !item->isVisible()) {
        return;
    }
    opacity *= item->opacity();
    if (opacity < 0.05) {
        return;
    }
    if (item != box && isText(item)) {
        const QString text = item->property("text").toString().trimmed();
        if (qEnvironmentVariableIsSet("LW_OVERFLOW_TRACE")) {
            const QRectF r = item->mapRectToItem(box, QRectF(0, 0, item->width(), item->height()));
            out << "text " << text.left(20) << " cw " << item->property("contentWidth").toReal() << " at "
                << r.x() << "," << r.y() << " " << r.width() << "x" << r.height() << " box " << box->width()
                << "x" << box->height() << " op " << opacity << "\n";
        }
        if (!text.isEmpty()) {
            const qreal cw = item->property("contentWidth").toReal();
            const qreal ch = item->property("contentHeight").toReal();
            const int align = item->property("horizontalAlignment").toInt();
            const qreal left = (align & Qt::AlignRight) ? item->width() - cw
                               : (align & Qt::AlignHCenter) ? (item->width() - cw) / 2.0 : 0.0;
            const QRectF at = item->mapRectToItem(box, QRectF(left, 0, cw, qMax(ch, item->height())));
            const qreal across = qMax(-at.left(), at.right() - box->width());
            const qreal down = qMax(-at.top(), at.bottom() - box->height());
            const bool inside = at.bottom() > 0 && at.top() < box->height();
            if (inside && opacity > 0.5 && (across > 3.0 || down > 8.0)) {
                out << "overflow frame " << frame << " across " << qRound(across) << " down " << qRound(down)
                    << " opacity " << QString::number(opacity, 'f', 2) << " : " << text.left(40) << "\n";
            }
        }
    }
    for (QQuickItem* child : item->childItems()) {
        reportOverflow(box, child, opacity, frame, out);
    }
}

void collectInk(QQuickItem* item, QList<QQuickItem*>& found) {
    if (item == nullptr) {
        return;
    }

    if (QString::fromUtf8(item->metaObject()->className()).endsWith(QStringLiteral("::InkItem"))) {
        found.append(item);
    }

    for (QQuickItem* child : item->childItems()) {
        collectInk(child, found);
    }
}

}  // namespace

namespace {

// The clock the scene's animations run on: moved on by the frame, not by the
// wall. Left to the wall, a run that draws eleven seconds of song in half a
// second of real time shows every fade and slide caught near its start.
class FrameClock final : public QAnimationDriver {
public:
    void step(qreal ms) {
        m_ms += ms;
        advance();
    }

    [[nodiscard]] qint64 elapsed() const override { return qRound64(m_ms); }

protected:
    // Counted from when the animations last started, as Qt reads it: with
    // the whole run's time in it, the first step after a rest would be as
    // long as the rest, and every animation would be over at once.
    void start() override {
        m_ms = 0.0;
        QAnimationDriver::start();
    }

private:
    qreal m_ms = 0.0;
};

}  // namespace

int main(int argc, char* argv[]) {
    qInstallMessageHandler(alsoSay);

    QGuiApplication app(argc, argv);
    FrameClock frameClock;
    frameClock.install();
    QCoreApplication::setApplicationName(QStringLiteral("ink-preview"));

    QCommandLineParser parser;
    parser.setApplicationDescription(
        QStringLiteral("Renders a theme offscreen on the graphics card and writes the frames "
                       "out as pictures."));
    parser.addHelpOption();

    const QCommandLineOption themeOption({QStringLiteral("t"), QStringLiteral("theme")},
                                         QStringLiteral("Which preset to draw."),
                                         QStringLiteral("name"),
                                         QStringLiteral("Ink"));
    const QCommandLineOption secondsOption({QStringLiteral("s"), QStringLiteral("seconds")},
                                           QStringLiteral("How much to draw."),
                                           QStringLiteral("count"),
                                           QStringLiteral("10"));
    const QCommandLineOption everyOption({QStringLiteral("e"), QStringLiteral("every")},
                                         QStringLiteral("Write out one frame in this many."),
                                         QStringLiteral("count"),
                                         QStringLiteral("15"));
    const QCommandLineOption outOption({QStringLiteral("o"), QStringLiteral("out")},
                                       QStringLiteral("Where to put the frames."),
                                       QStringLiteral("directory"),
                                       QStringLiteral("ink-frames"));
    const QCommandLineOption widthOption(QStringLiteral("width"),
                                         QStringLiteral("Across."),
                                         QStringLiteral("pixels"),
                                         QStringLiteral("1920"));
    const QCommandLineOption heightOption(QStringLiteral("height"),
                                          QStringLiteral("Down."),
                                          QStringLiteral("pixels"),
                                          QStringLiteral("1080"));
    const QCommandLineOption quietOption(
        QStringLiteral("quiet-after"),
        QStringLiteral("Stop the pretend music after this many seconds, to watch it settle."),
        QStringLiteral("seconds"),
        QStringLiteral("0"));

    parser.addOption(themeOption);
    parser.addOption(secondsOption);
    parser.addOption(everyOption);
    parser.addOption(outOption);
    parser.addOption(widthOption);
    parser.addOption(heightOption);
    const QCommandLineOption setOption(
        QStringLiteral("set"),
        QStringLiteral("Change one of the theme's numbers, as layer.key=value. May be given "
                       "more than once."),
        QStringLiteral("change"));

    parser.addOption(quietOption);
    const QCommandLineOption dumpOption(
        QStringLiteral("dump-state"),
        QStringLiteral("Write the simulation's own state out as a picture, and the record of "
                       "where everything has been as a list of numbers, at this frame."),
        QStringLiteral("frame"));

    const QCommandLineOption clickOption(
        QStringLiteral("click"),
        QStringLiteral("Beat the pretend drum at this tempo and write a line per frame to "
                       "timing.csv: when the beat landed, what the engine made of it, and how "
                       "much ink was on the paper. Reads the picture back every frame, so use "
                       "a small one."),
        QStringLiteral("bpm"));

    const QCommandLineOption volumeOption(
        QStringLiteral("volume"),
        QStringLiteral("How far the player's volume slider is up, in per cent, for the test "
                       "track. What is captured from a machine is post-volume, so this is "
                       "what the gain stage has to undo."),
        QStringLiteral("percent"),
        QStringLiteral("100"));

    const QCommandLineOption trackOption(
        QStringLiteral("track"),
        QStringLiteral("Play a written-out test track instead of the pretend beat: a held pad, "
                       "a swell, a drop, a rhythmic passage and then silence. Writes a line a "
                       "frame to track.csv along with where each section begins, and renders "
                       "the whole of it."));

    // A picture to draw under the scene, for looking at ink that takes its
    // colour from the wallpaper. Without one there is no wallpaper, which
    // is a dark ground.
    const QCommandLineOption wallpaperOption(
        QStringLiteral("wallpaper"),
        QStringLiteral("Draw this picture as the wallpaper under the scene."),
        QStringLiteral("file"));

    // Album art for the song, which is what a card or a record shows; and
    // the song's name and singer to go with it.
    const QCommandLineOption artworkOption(
        QStringLiteral("artwork"),
        QStringLiteral("Hand this picture over as the playing song's album art."),
        QStringLiteral("file"));

    const QCommandLineOption enlargeOption(
        QStringLiteral("enlarge"),
        QStringLiteral("Make that picture large first, as the application does with a player's, "
                       "and leave it beside the frames as artwork-large.png."));
    parser.addOption(enlargeOption);

    const QCommandLineOption noWordsOption(
        QStringLiteral("no-words"),
        QStringLiteral("Leave the words out, as a theme's card in the gallery does."));
    const QCommandLineOption stillOption(
        QStringLiteral("still"),
        QStringLiteral("Also write the last frame, made small, as this JPEG: the picture a "
                       "gallery card ships with."),
        QStringLiteral("file"));
    const QCommandLineOption stillBoxOption(
        QStringLiteral("still-box"),
        QStringLiteral("Only this part of the frame in the still: left, top, width and height, "
                       "in pixels, with commas between."),
        QStringLiteral("box"));
    parser.addOption(noWordsOption);
    parser.addOption(stillOption);
    parser.addOption(stillBoxOption);
    parser.addOption(wallpaperOption);
    parser.addOption(artworkOption);
    parser.addOption(setOption);
    parser.addOption(dumpOption);
    parser.addOption(clickOption);
    parser.addOption(trackOption);
    const QCommandLineOption soundOption(
        QStringLiteral("sound"),
        QStringLiteral("Play this recording, a WAV of 16-bit samples at 48 kHz, as --track "
                       "plays the test track, and render the whole of it."),
        QStringLiteral("file"));
    parser.addOption(soundOption);
    const QCommandLineOption listOption(
        QStringLiteral("list-settings"),
        QStringLiteral("Write out every setting the editor offers for this theme, a line each "
                       "(layer, key, type, lowest, highest, value, choices), and stop."));
    parser.addOption(listOption);
    parser.addOption(volumeOption);
    const QCommandLineOption nextSongOption(
        QStringLiteral("next-song-at"),
        QStringLiteral("Change to another song this many seconds in, to see how a look "
                       "goes from one song to the next."),
        QStringLiteral("seconds"));
    parser.addOption(nextSongOption);
    // A setting changed while the scene runs, as the editor changes it: to
    // see a look go from one card or one layout to another, not just start
    // in it.
    const QCommandLineOption thenOption(
        QStringLiteral("then"),
        QStringLiteral("Change a setting this many seconds in, as seconds:layer.key=value. "
                       "Can be given more than once."),
        QStringLiteral("change"));
    parser.addOption(thenOption);
    // Words of one's own, for seeing how long lines and long words sit in a
    // card or a layout: a line of the file to each four seconds.
    const QCommandLineOption wordsOption(
        QStringLiteral("words"),
        QStringLiteral("Sing the lines of this text file instead of the placeholder song, "
                       "one every four seconds."),
        QStringLiteral("file"));
    parser.addOption(wordsOption);
    // Where the song is and how long it lasts, for the cards that show it.
    const QCommandLineOption songAtOption(
        QStringLiteral("song-at"),
        QStringLiteral("How far into the song the drawing starts, in seconds."),
        QStringLiteral("seconds"),
        QStringLiteral("80"));
    const QCommandLineOption songLengthOption(
        QStringLiteral("song-length"),
        QStringLiteral("How long the song is, in seconds; 0 for a player that does not say."),
        QStringLiteral("seconds"),
        QStringLiteral("201"));
    parser.addOption(songAtOption);
    parser.addOption(songLengthOption);
    // The cards write both out.
    const QCommandLineOption titleOption(
        QStringLiteral("title"),
        QStringLiteral("What the song is called."),
        QStringLiteral("name"),
        QStringLiteral("Placeholder Song"));
    const QCommandLineOption artistOption(
        QStringLiteral("artist"),
        QStringLiteral("Who sings it."),
        QStringLiteral("name"),
        QStringLiteral("The Placeholders"));
    parser.addOption(titleOption);
    parser.addOption(artistOption);
    // The editor's preview draws the heavy parts small: this many of their
    // pixels to one of the screen's, for seeing what that looks like.
    const QCommandLineOption drawScaleOption(
        QStringLiteral("draw-scale"),
        QStringLiteral("Work the shaders and the ink out at this share of their size, 0.1 to 1."),
        QStringLiteral("share"),
        QStringLiteral("1"));
    parser.addOption(drawScaleOption);
    const QCommandLineOption pauseOption(
        QStringLiteral("pause-at"),
        QStringLiteral("Pause the song this many seconds in."),
        QStringLiteral("seconds"));
    parser.addOption(pauseOption);
    const QCommandLineOption motionOption(
        QStringLiteral("motion"),
        QStringLiteral("Draw as with the system's animation effects on or off, whatever they "
                       "are on this machine."),
        QStringLiteral("on|off"));
    parser.addOption(motionOption);
    // One of the full-screen screens instead of the wallpaper.
    const QCommandLineOption screenOption(
        QStringLiteral("screen"),
        QStringLiteral("Draw this full-screen screen instead of the wallpaper: belt, side and so on."),
        QStringLiteral("name"));
    parser.addOption(screenOption);
    const QCommandLineOption clockOption(
        QStringLiteral("clock"),
        QStringLiteral("The time of day a screen shows, as hours:minutes."),
        QStringLiteral("time"),
        QStringLiteral("10:09"));
    parser.addOption(clockOption);
    const QCommandLineOption screenSetOption(
        QStringLiteral("screen-set"),
        QStringLiteral("Something chosen about that screen, as name=value: lyrics=#ffffff, "
                       "background=album, swap=false, look=record. May be given more than once."),
        QStringLiteral("name=value"));
    parser.addOption(screenSetOption);
    const QCommandLineOption timesOption(
        QStringLiteral("times"),
        QStringLiteral("When each line of --words begins, in seconds from the start of the drawing, "
                       "with commas between, instead of one every four seconds."),
        QStringLiteral("seconds"));
    parser.addOption(timesOption);
    parser.process(app);
    struct Later {
        qreal atMs;
        QString layer;
        QString key;
        QString value;
        bool done = false;
    };
    QList<Later> later;
    for (const QString& change : parser.values(thenOption)) {
        const qsizetype colon = change.indexOf(QLatin1Char(':'));
        const qsizetype dot = change.indexOf(QLatin1Char('.'), colon);
        const qsizetype split = change.indexOf(QLatin1Char('='), dot);
        if (colon < 0 || dot < 0 || split < 0) {
            out() << "a later change is seconds:layer.key=value, not " << change << "\n";
            return 1;
        }
        later.append({change.left(colon).toDouble() * 1000.0, change.mid(colon + 1, dot - colon - 1),
                      change.mid(dot + 1, split - dot - 1), change.mid(split + 1)});
    }
    const qreal nextSongAtMs = parser.isSet(nextSongOption)
                                   ? parser.value(nextSongOption).toDouble() * 1000.0
                                   : -1.0;
    const qreal pauseAtMs =
        parser.isSet(pauseOption) ? parser.value(pauseOption).toDouble() * 1000.0 : -1.0;
    bool paused = false;
    bool changedSong = false;
    bool gaveNextWords = false;

    const QSize size(parser.value(widthOption).toInt(), parser.value(heightOption).toInt());
    const int seconds = parser.value(secondsOption).toInt();
    const int every = qMax(1, parser.value(everyOption).toInt());
    const int quietAfter = parser.value(quietOption).toInt();

    QDir where(parser.value(outOption));
    if (!where.exists() && !where.mkpath(QStringLiteral("."))) {
        out() << "could not make " << where.absolutePath() << "\n";
        return 1;
    }

    for (const QString& old : where.entryList({QStringLiteral("*.png")}, QDir::Files)) {
        QFile::remove(where.filePath(old));
    }

    lw::view::registerQmlTypes();

    // The theme, out of the same place the application reads it from. A
    // name is a file name there, so it is looked for without case.
    const lw::view::ThemeLoader loader;

    QString wanted;
    for (const QString& name : loader.availableThemes()) {
        if (name.compare(parser.value(themeOption), Qt::CaseInsensitive) == 0) {
            wanted = name;
            break;
        }
    }

    if (wanted.isEmpty()) {
        out() << "no theme called " << parser.value(themeOption) << ". there is "
              << loader.availableThemes().join(QStringLiteral(", ")) << "\n";
        return 1;
    }

    const QJsonObject read = loader.loadByName(wanted);
    if (read.isEmpty()) {
        out() << "could not read the theme " << wanted << "\n";
        return 1;
    }

    lw::style::StyleDocument document = lw::style::StyleDocument::fromJson(read);

    // Numbers changed on the way in, so that a run can be tried against
    // another value without the theme file being edited for it.
    for (const QString& change : parser.values(setOption)) {
        const qsizetype split = change.indexOf(QLatin1Char('='));
        const qsizetype dot = change.indexOf(QLatin1Char('.'));

        if (split < 0 || dot < 0 || dot > split) {
            out() << "a change is layer.key=value, not " << change << "\n";
            return 1;
        }

        const QString layer = change.left(dot);
        const QString key = change.mid(dot + 1, split - dot - 1);
        const QString value = change.mid(split + 1);

        bool isNumber = false;
        const double asNumber = value.toDouble(&isNumber);

        // A word, a number, or one of the two words that are not words: the
        // document keeps a type as well as a value, and a switch handed the
        // string "true" is a switch that refuses it.
        const bool isYes = value.compare(QStringLiteral("true"), Qt::CaseInsensitive) == 0;
        const bool isNo = value.compare(QStringLiteral("false"), Qt::CaseInsensitive) == 0;

        const QVariant asked = isNumber          ? QVariant(asNumber)
                               : (isYes || isNo) ? QVariant(isYes)
                                                 : QVariant(value);

        // Setting a value to what it already is is refused, and is not a
        // failure: it is a sweep that happens to include the theme's own
        // number.
        const QVariant already = document.resolved(layer).value(key);
        if (already.isValid() && already.toString() == asked.toString()) {
            out() << "kept " << layer << "." << key << " = " << value << "\n";
            continue;
        }

        if (!document.setValue(layer, key, asked)) {
            out() << "could not set " << layer << "." << key << "\n";
            return 1;
        }

        // What the document took, not what it was asked for. A value past
        // the end of a schema's range is clamped without a word said, and
        // an afternoon of sweeping a number that never moved is what that
        // costs.
        const QVariant took = document.resolved(layer).value(key);

        out() << "set " << layer << "." << key << " = " << took.toString();
        if (took.toString() != asked.toString()) {
            out() << "  (asked for " << value << "; the schema would not go that far)";
        }
        out() << "\n";
    }

    if (parser.isSet(listOption)) {
        for (const lw::style::StyleLayer& layer : document.layers()) {
            const lw::style::LayerSchema* schema = lw::style::styleSchema().layer(layer.type);
            if (schema == nullptr) {
                continue;
            }
            const QVariantMap values = document.resolved(layer.id);
            for (const lw::style::PropertySpec& spec : schema->properties) {
                if (lw::style::styleSchema().groupLabel(spec.group).isEmpty() ||
                    !spec.appliesTo(values)) {
                    continue;
                }
                out() << layer.id << '\t' << layer.type << '\t' << spec.key << '\t'
                      << static_cast<int>(spec.type) << '\t' << spec.minimum << '\t'
                      << spec.maximum << '\t' << values.value(spec.key).toString() << '\t'
                      << spec.options.join(QLatin1Char('|')) << '\t' << spec.group << "\n";
            }
        }
        out().flush();
        return 0;
    }

    if (parser.isSet(noWordsOption)) {
        document.setLayerEnabled(QString::fromUtf8(lw::style::kLyricsLayerId), false);
    }

    lw::state::LyricsStatePublisher publisher;
    lw::state::InProcessStateSource source(publisher);
    lw::view::LyricsViewModel model(source);

    if (parser.isSet(motionOption)) {
        model.pinReduceMotion(parser.value(motionOption) == QStringLiteral("off"));
    }

    if (parser.isSet(wallpaperOption)) {
        model.setWallpaperUrl(QUrl::fromLocalFile(parser.value(wallpaperOption)));
    }

    lw::audio::SimulatedRhythmSource rhythm;
    rhythm.setRunning(false);

    // The written-out track, when one was asked for. It is a source of its
    // own rather than a mode of the pretend beat, because what it is for is
    // being played once from the top with its answers known.
    const bool playingTrack = parser.isSet(trackOption) || parser.isSet(soundOption);
    lw::tools::TestTrack track;
    if (parser.isSet(soundOption) && !track.playFile(parser.value(soundOption))) {
        out() << "could not read " << parser.value(soundOption)
              << ": it has to be a WAV of 16-bit samples at 48 kHz\n";
        return 1;
    }

    if (playingTrack) {
        track.setVolume(parser.value(volumeOption).toDouble() / 100.0);
        model.setRhythmSource(&track);
    } else {
        model.setRhythmSource(&rhythm);
    }

    // A click track at a tempo somebody chose, and a note of the exact
    // frame each click landed on.
    //
    // This is the only way to say what the delay between a beat and the ink
    // answering it actually is. Watching it and counting is not a
    // measurement, and the question is worth a number: a beat that lands
    // two frames late is a beat somebody feels.
    const bool clicking = parser.isSet(clickOption);
    QList<int> clickedOn;
    int nowFrame = 0;

    if (clicking) {
        const qreal bpm = parser.value(clickOption).toDouble();
        if (bpm > 0.0) {
            rhythm.setBpm(bpm);
        }

        QObject::connect(&rhythm,
                         &lw::core::IRhythmSource::beat,
                         &rhythm,
                         [&clickedOn, &nowFrame](qreal) { clickedOn.append(nowFrame); });
    }

    // Somewhere in the middle, as a song mostly is when it is looked at.
    const qint64 songAtMs = static_cast<qint64>(parser.value(songAtOption).toDouble() * 1000.0);
    const qint64 songLengthMs = static_cast<qint64>(parser.value(songLengthOption).toDouble() * 1000.0);

    publisher.setPlaybackState(lw::core::PlaybackState::Playing);
    publisher.setTrack(
        {parser.value(titleOption), parser.value(artistOption), {}, songLengthMs, {}});
    publisher.setLyrics(lw::core::LyricsDocument::synced(
        {{songAtMs, QStringLiteral("First line of the placeholder song")},
         {songAtMs + 4000, QStringLiteral("Second line, a little longer than the one before it")},
         {songAtMs + 8000, QStringLiteral("And a third to come after them")}}));
    if (parser.isSet(wordsOption)) {
        QFile file(parser.value(wordsOption));
        if (file.open(QIODevice::ReadOnly | QIODevice::Text)) {
            QList<lw::core::LyricsLine> lines;
            const QStringList told = parser.isSet(timesOption)
                                         ? parser.value(timesOption).split(QLatin1Char(','))
                                         : QStringList{};
            for (const QString& line : QString::fromUtf8(file.readAll()).split(QLatin1Char('\n'))) {
                if (!line.trimmed().isEmpty()) {
                    const qint64 at = lines.size() < told.size()
                                          ? static_cast<qint64>(told.at(lines.size()).toDouble() * 1000.0)
                                          : static_cast<qint64>(lines.size()) * 4000;
                    lines.append({songAtMs + at, line.trimmed()});
                }
            }
            publisher.setLyrics(lw::core::LyricsDocument::synced(lines));

            // An LRC file says when its lines, and its words, are sung.
            file.seek(0);
            const lw::core::LyricsDocument timed =
                lw::core::parseLrc(QString::fromUtf8(file.readAll())).document;
            if (timed.kind() == lw::core::LyricsKind::Synced) {
                lines = timed.lines();
                for (lw::core::LyricsLine& line : lines) {
                    line.timeMs += songAtMs;
                    for (lw::core::SungWord& word : line.words) {
                        word.startMs += songAtMs;
                        word.endMs = word.hasEnd() ? word.endMs + songAtMs : 0;
                    }
                }
                publisher.setLyrics(lw::core::LyricsDocument::synced(lines));
            }
        }
    }

    if (parser.isSet(artworkOption)) {
        QString artwork = parser.value(artworkOption);
        if (parser.isSet(enlargeOption)) {
            const std::atomic<bool> goOn = false;
            QElapsedTimer took;
            took.start();
            const QImage large = lw::artwork::enlargedCover(
                QImage(artwork), std::clamp(QThread::idealThreadCount() / 2, 1, 4), goOn);
            out() << "enlarged the artwork to " << large.width() << "x" << large.height() << " in "
                  << took.elapsed() << " ms\n";
            const QString kept = QDir(parser.value(outOption))
                                      .filePath(QStringLiteral("artwork-large.png"));
            if (QDir().mkpath(parser.value(outOption)) && large.save(kept)) {
                artwork = kept;
            }
        }
        QFile art(artwork);
        if (art.open(QIODevice::ReadOnly)) {
            const QColor accent = lw::style::accentFromArtwork(art.readAll());
            publisher.setArtworkPath(QFileInfo(art).absoluteFilePath());
            if (accent.isValid()) {
                publisher.setAccentColor(accent.name());
            }
        }
    }
    publisher.setStyle(document.toJson());

    // A window that is never shown, drawn through a render control so that
    // it goes to the card rather than to a painter.
    QQuickRenderControl control;
    auto window = std::make_unique<QQuickWindow>(&control);
    window->setGeometry(0, 0, size.width(), size.height());
    window->setColor(Qt::black);

    // The card is asked to time itself, for saying what a frame costs it.
    QQuickGraphicsConfiguration graphics;
    graphics.setTimestamps(true);
    window->setGraphicsConfiguration(graphics);

    if (!control.initialize()) {
        out() << "no graphics device to draw with\n";
        return 1;
    }

    QRhi* rhi = control.rhi();
    out() << "drawing with " << rhi->backendName() << " at " << size.width() << "x" << size.height()
          << "\n";

    std::unique_ptr<QRhiTexture> texture(
        rhi->newTexture(QRhiTexture::RGBA8,
                        size,
                        1,
                        QRhiTexture::RenderTarget | QRhiTexture::UsedAsTransferSource));
    if (!texture->create()) {
        out() << "could not make somewhere to draw\n";
        return 1;
    }

    // With a depth buffer, as a window has: the scene graph draws solid
    // items front to back and leaves it to depth to keep the front ones on
    // top. Without one, what is behind is painted over them, and a solid
    // plate or card face is missing from the picture.
    std::unique_ptr<QRhiRenderBuffer> depth(
        rhi->newRenderBuffer(QRhiRenderBuffer::DepthStencil, size, 1));
    if (!depth->create()) {
        out() << "could not make a depth buffer\n";
        return 1;
    }

    QRhiTextureRenderTargetDescription described({texture.get()});
    described.setDepthStencilBuffer(depth.get());
    std::unique_ptr<QRhiTextureRenderTarget> target(rhi->newTextureRenderTarget(described));
    std::unique_ptr<QRhiRenderPassDescriptor> pass(target->newCompatibleRenderPassDescriptor());

    target->setRenderPassDescriptor(pass.get());
    if (!target->create()) {
        out() << "could not make somewhere to draw\n";
        return 1;
    }

    window->setRenderTarget(QQuickRenderTarget::fromRhiRenderTarget(target.get()));

    QQmlEngine engine;
    const bool drawsScreen = parser.isSet(screenOption);
    QQmlComponent component(&engine,
                            QUrl(drawsScreen ? QStringLiteral("qrc:/lw/view/ScreenView.qml")
                                             : QStringLiteral("qrc:/lw/view/LyricsView.qml")));

    if (component.isError()) {
        out() << component.errorString();
        return 1;
    }

    QVariantMap first{{QStringLiteral("lyrics"), QVariant::fromValue(static_cast<QObject*>(&model))}};
    if (drawsScreen) {
        const QStringList time = parser.value(clockOption).split(QLatin1Char(':'));
        first.insert(QStringLiteral("look"), parser.value(screenOption));
        QVariantMap chosen;
        for (const QString& each : parser.values(screenSetOption)) {
            const QString value = each.section(QLatin1Char('='), 1);
            const bool isFlag = value == QStringLiteral("true") || value == QStringLiteral("false");
            chosen.insert(each.section(QLatin1Char('='), 0, 0),
                          isFlag ? QVariant(value == QStringLiteral("true")) : QVariant(value));
        }
        first.insert(QStringLiteral("options"),
                     QVariantMap{{parser.value(screenOption), chosen}});
        first.insert(QStringLiteral("width"), size.width());
        first.insert(QStringLiteral("height"), size.height());
        first.insert(QStringLiteral("pinnedTime"),
                     QVariantMap{{QStringLiteral("h"), time.value(0).toInt()},
                                 {QStringLiteral("m"), time.value(1).toInt()},
                                 {QStringLiteral("s"), 36}});
    }
    std::unique_ptr<QObject> made(component.createWithInitialProperties(first));

    auto* view = qobject_cast<QQuickItem*>(made.get());
    if (view == nullptr) {
        out() << "the view is not an item\n";
        return 1;
    }
    if (!drawsScreen) {
        view->setProperty("drawScale", qBound(0.1, parser.value(drawScaleOption).toDouble(), 1.0));
    }

    // The scene keeps a clock of its own, one tick per frame the screen
    // draws. Here the step is pinned instead, so that the same ten seconds
    // of ink come out the same twice over -- and two clocks on one scene
    // move it on twice, which made every run here drift against its own
    // frame count by about a third.
    if (QObject* clock = view->findChild<QObject*>(QStringLiteral("sceneClock"))) {
        // Written through QQmlProperty rather than set on the object,
        // because the property has a binding behind it and only this takes
        // the binding away. Setting it plainly leaves the binding to work
        // it out again on the next change, and the clock comes back on.
        QQmlProperty(clock, QStringLiteral("running")).write(false);
    } else if (!drawsScreen) {
        out() << "the scene clock could not be found; timings here will not be the "
                 "scene's own"
              << Qt::endl;
    }

    view->setParentItem(window->contentItem());
    view->setWidth(size.width());
    view->setHeight(size.height());

    // A step of a sixtieth, pinned, so the run is the same every time and
    // takes as long as it takes rather than as long as it lasts.
    constexpr qreal kStepMs = 1000.0 / 60.0;

    // The test track is as long as it is: playing half of it would be
    // playing half of its sections.
    const double runForMs = track.playingFile()        ? track.fileLengthMs()
                            : playingTrack ? lw::tools::TestTrack::lengthMs()
                                           : seconds * 1000.0;
    const int frames = static_cast<int>(runForMs / kStepMs);

    if (!playingTrack) {
        rhythm.setRunning(true);
    }

    const int dumpAt = parser.isSet(dumpOption) ? parser.value(dumpOption).toInt() : -1;

    // How long each frame took on the card, so that what a quality level
    // costs can be said without taking over anybody's screen.
    QList<qint64> took;
    took.reserve(frames);
    QList<qint64> onTheCard;
    onTheCard.reserve(frames);
    QStringList longOnTheCard;

    // And how long the scene took to work out what to draw, which for a screen is
    // where a new line is set.
    QList<qint64> thought;
    thought.reserve(frames);
    QElapsedTimer thinking;

    QElapsedTimer drawing;

    // What the engine made of each click, and what was on the paper, one
    // line a frame.
    QList<QByteArray> timing;
    if (clicking) {
        timing.append(QByteArrayLiteral("frame,ms,clicked,beatStrength,burst,pulse,flow,ink,core"));
    }

    QList<QByteArray> played;
    if (playingTrack) {
        played.append(QByteArrayLiteral(
            "frame,ms,section,intensity,character,buildUp,drop,silent,beatStrength,burst,flow,"
            "bass,mid,treble,gain,secondary"));
    }

    // Said once, before anything is drawn: this loop is the scene's clock.
    //
    // Until a scene is told that, it runs a timer of its own, and a timer
    // that is still running when the scene is also being stepped by hand
    // moves it on about half as much again -- which is a settle that looks
    // two thirds the length it is, and a measurement of it that is wrong
    // in the same direction every time.
    model.style()->advance(0.0);

    // The frame the scene stopped moving on, if it did.
    int stoppedAt = -1;

    QImage lastKept;
    int written = 0;
    QElapsedTimer sinceStart;
    sinceStart.start();
    for (int frame = 0; frame < frames; ++frame) {
        const qreal atMs = frame * kStepMs;
        nowFrame = frame;

        // A screen follows the song by the clock on the wall, so its frames are drawn no
        // faster than they would be shown.
        if (drawsScreen && atMs > sinceStart.elapsed()) {
            QThread::usleep(static_cast<unsigned long>((atMs - sinceStart.elapsed()) * 1000.0));
        }

        // The song moves on with the frames, so the words change line when
        // the placeholder lyrics say they do and a style's change from one
        // line to the next is drawn as it would be on the desktop.
        const qint64 positionMs = (changedSong ? 0 : songAtMs) + static_cast<qint64>(atMs);
        publisher.setPositionMs(positionMs);
        const QList<lw::core::LyricsLine>& sungLines = publisher.state().document.lines();
        int sungNow = -1;
        while (sungNow + 1 < sungLines.size() && sungLines.at(sungNow + 1).timeMs <= positionMs) {
            ++sungNow;
        }
        publisher.setActiveLineIndex(sungNow);

        // The next song as the application gives it: its name at once, with
        // no words, and its words a moment later, once they are found.
        if (nextSongAtMs >= 0 && !changedSong && atMs >= nextSongAtMs) {
            changedSong = true;
            publisher.beginTrack({QStringLiteral("Another Song"), QStringLiteral("Someone Else"), {}, 0, {}});
            publisher.setLyrics(lw::core::LyricsDocument{});
        }
        if (changedSong && !gaveNextWords && atMs >= nextSongAtMs + 700.0) {
            gaveNextWords = true;
            publisher.setLyrics(lw::core::LyricsDocument::synced(
                {{0, QStringLiteral("The next song begins here")},
                 {4000, QStringLiteral("And carries on a while")}}));
        }

        if (pauseAtMs >= 0.0 && !paused && atMs >= pauseAtMs) {
            paused = true;
            publisher.setPlaybackState(lw::core::PlaybackState::Paused);
        }

        for (Later& change : later) {
            if (change.done || atMs < change.atMs) {
                continue;
            }
            change.done = true;
            bool isNumber = false;
            const double asNumber = change.value.toDouble(&isNumber);
            const bool isYes = change.value.compare(QStringLiteral("true"), Qt::CaseInsensitive) == 0;
            const bool isNo = change.value.compare(QStringLiteral("false"), Qt::CaseInsensitive) == 0;
            const QVariant asked = isNumber          ? QVariant(asNumber)
                                   : (isYes || isNo) ? QVariant(isYes)
                                                     : QVariant(change.value);
            if (document.setValue(change.layer, change.key, asked)) {
                publisher.setStyle(document.toJson());
                out() << "then " << change.layer << "." << change.key << " = " << change.value << "\n";
            } else {
                out() << "could not change " << change.layer << "." << change.key << "\n";
            }
        }

        if (quietAfter > 0 && atMs >= quietAfter * 1000.0) {
            rhythm.setRunning(false);
        }

        if (playingTrack) {
            track.advance(kStepMs);
        } else {
            rhythm.advance(static_cast<qint64>(kStepMs));
        }

        // Only while the scene says it is moving, which is exactly what
        // the view does. It matters: the thing most worth watching here is
        // what happens after the music stops, and a loop that advanced
        // regardless would show a settle the real scene never runs.
        const bool moving = model.style()->isMoving();
        if (moving) {
            model.style()->advance(kStepMs);
        }

        thinking.start();
        frameClock.step(kStepMs);

        if (!moving && stoppedAt < 0 && frame > 0) {
            stoppedAt = frame;
            out() << "the scene stopped moving at " << (atMs / 1000.0) << " s" << Qt::endl;
            out().flush();
        }

        if (playingTrack) {
            // Both sides of it: what the listening made of the track, and
            // what the ink was told to do about that. A row that disagrees
            // with the section it is in is the thing being looked for.
            qreal burst = 0.0;
            qreal flow = 0.0;
            qreal intensity = 0.0;
            qreal character = 0.0;
            qreal buildUp = 0.0;
            qreal dropped = 0.0;
            bool silent = true;
            qreal secondary = 0.0;

            for (const QVariant& entry : model.style()->elements()) {
                const QVariantMap element = entry.toMap();
                if (element.value(QStringLiteral("type")).toString() != QStringLiteral("ink")) {
                    continue;
                }

                burst = element.value(QStringLiteral("burst")).toReal();
                flow = element.value(QStringLiteral("flow")).toReal();
                intensity = element.value(QStringLiteral("intensity")).toReal();
                character = element.value(QStringLiteral("character")).toReal();
                buildUp = element.value(QStringLiteral("buildUp")).toReal();
                dropped = element.value(QStringLiteral("drop")).toReal();
                silent = element.value(QStringLiteral("silent")).toBool();
                secondary = element.value(QStringLiteral("secondary")).toReal();
                break;
            }

            // The track's own clock, not the loop's count of frames: it has
            // already been moved on by one step when this is read, and a
            // row labelled with the moment before the one it describes is
            // a row that puts the drop in the wrong section.
            const qreal trackMs = track.elapsedMs();

            played.append(
                QByteArray::number(frame) + ',' + QByteArray::number(trackMs, 'f', 1) + ',' +
                lw::tools::nameOfSection(
                    lw::tools::TestTrack::sectionAtMs(static_cast<int>(trackMs)))
                    .toUtf8() +
                ',' + QByteArray::number(intensity, 'f', 5) + ',' +
                QByteArray::number(character, 'f', 5) + ',' + QByteArray::number(buildUp, 'f', 5) +
                ',' + QByteArray::number(dropped, 'f', 5) + ',' + (silent ? "1" : "0") + ',' +
                QByteArray::number(track.frame().beatStrength, 'f', 5) + ',' +
                QByteArray::number(burst, 'f', 5) + ',' + QByteArray::number(flow, 'f', 5) + ',' +
                QByteArray::number(track.frame().bass, 'f', 5) + ',' +
                QByteArray::number(track.frame().mid, 'f', 5) + ',' +
                QByteArray::number(track.frame().treble, 'f', 5) + ',' +
                QByteArray::number(track.gain(), 'f', 4) + ',' +
                QByteArray::number(secondary, 'f', 4));
        }

        QList<QQuickItem*> inks;
        collectInk(view, inks);

        if (frame == 0) {
            out() << "found " << inks.size() << " ink item(s) to drive\n";
            out().flush();
        }

        // Every ink in the scene is told how long a step is, so that what
        // comes out does not depend on how fast this loop happens to run.
        for (QQuickItem* item : inks) {
            item->setProperty("stepMs", kStepMs);

            if (frame == dumpAt) {
                item->setProperty("dumpStateTo", where.filePath(QStringLiteral("state.png")));
                item->setProperty("dumpTrailsTo", where.filePath(QStringLiteral("trails.txt")));
            }
        }

        QCoreApplication::processEvents();

        thought.append(thinking.nsecsElapsed() / 1000);

        // What the flow is doing, once a second, because a picture that
        // comes out wrong says nothing about which number is wrong.
        if (frame % 60 == 0) {
            for (const QVariant& entry : model.style()->elements()) {
                const QVariantMap element = entry.toMap();
                if (element.value(QStringLiteral("type")).toString() != QStringLiteral("ink")) {
                    continue;
                }

                out() << "  " << (atMs / 1000.0) << "s"
                      << "  burst=" << element.value(QStringLiteral("burst")).toReal()
                      << "  flow=" << element.value(QStringLiteral("flow")).toReal()
                      << "  turbulence=" << element.value(QStringLiteral("turbulence")).toReal()
                      << "  settle=" << element.value(QStringLiteral("settle")).toReal()
                      << "  travelled=" << element.value(QStringLiteral("travelled")).toReal()
                      << "\n";
                out().flush();
            }
        }

        drawing.restart();

        control.polishItems();
        control.beginFrame();
        // Of the last frame it has finished with.
        if (frame > 30) {
            const double onIt = control.commandBuffer()->lastCompletedGpuTime();
            if (onIt > 0.0) {
                onTheCard.append(static_cast<qint64>(onIt * 1e6));
                if (onIt > 0.004) {
                    longOnTheCard.append(QStringLiteral("%1:%2").arg(frame).arg(onTheCard.last()));
                }
            }
        }
        control.sync();
        control.render();

        const bool keeping = frame % every == 0;

        if (!clicking && !keeping) {
            control.endFrame();
            took.append(drawing.nsecsElapsed() / 1000);
            continue;
        }

        QRhiReadbackResult result;
        askForTheFrame(rhi, control.commandBuffer(), texture.get(), &result);

        // Ending the frame is what hands the work over, so the picture
        // only exists after this and not before it.
        control.endFrame();
        took.append(drawing.nsecsElapsed() / 1000);

        const QImage picture = theFrame(result, size);
        if (picture.isNull()) {
            out() << "the card gave nothing back for frame " << frame << "\n";
            return 1;
        }

        if (clicking) {
            // How much ink is on the paper this frame. The lyrics are on it
            // too and never move, so they are a constant that comes out in
            // the wash when a rise is what is being looked for.
            qint64 lit = 0;
            qint64 middle = 0;
            qint64 middleCount = 0;

            // The whole paper, and the third of it the core wanders about
            // in. A beat makes a handful of new bundles at the core, and
            // against the hundreds of strands already drawn that is a
            // rounding error on the whole picture but plain in the middle.
            const int fromRow = picture.height() / 3;
            const int toRow = picture.height() - fromRow;
            const int fromColumn = picture.width() / 3;
            const int toColumn = picture.width() - fromColumn;

            for (int row = 0; row < picture.height(); ++row) {
                const auto* line = reinterpret_cast<const QRgb*>(picture.constScanLine(row));
                const bool down = row >= fromRow && row < toRow;

                for (int column = 0; column < picture.width(); ++column) {
                    const int grey = qGray(line[column]);
                    lit += grey;

                    if (down && column >= fromColumn && column < toColumn) {
                        middle += grey;
                        ++middleCount;
                    }
                }
            }

            const qreal ink =
                static_cast<qreal>(lit) / (picture.width() * picture.height() * 255.0);
            const qreal core =
                middleCount > 0 ? static_cast<qreal>(middle) / (middleCount * 255.0) : 0.0;

            qreal burst = 0.0;
            qreal pulse = 0.0;
            qreal flow = 0.0;

            for (const QVariant& entry : model.style()->elements()) {
                const QVariantMap element = entry.toMap();
                if (element.value(QStringLiteral("type")).toString() != QStringLiteral("ink")) {
                    continue;
                }

                burst = element.value(QStringLiteral("burst")).toReal();
                pulse = element.value(QStringLiteral("pulse")).toReal();
                flow = element.value(QStringLiteral("flow")).toReal();
                break;
            }

            timing.append(QByteArray::number(frame) + ',' + QByteArray::number(atMs, 'f', 2) + ',' +
                          (clickedOn.contains(frame) ? "1" : "0") + ',' +
                          QByteArray::number(rhythm.beatStrength(), 'f', 5) + ',' +
                          QByteArray::number(burst, 'f', 5) + ',' +
                          QByteArray::number(pulse, 'f', 5) + ',' +
                          QByteArray::number(flow, 'f', 5) + ',' + QByteArray::number(ink, 'f', 7) +
                          ',' + QByteArray::number(core, 'f', 7));
        }

        if (!keeping) {
            continue;
        }

        lastKept = picture;

        if (QQuickItem* box = findNamed(view, QStringLiteral("lyricsBox"))) {
            reportOverflow(box, box, 1.0, frame, out());
        } else if (written == 0) {
            out() << "no words box to check\n";
        }

        const QString at =
            where.filePath(QStringLiteral("frame-%1.png").arg(written, 4, 10, QLatin1Char('0')));

        if (!picture.save(at)) {
            out() << "could not write " << at << "\n";
            return 1;
        }

        ++written;
    }

    out() << "wrote " << written << " frames to " << where.absolutePath() << "\n";

    // The gallery's picture: wide enough for a card twice over, which is
    // what a screen at double density draws one at.
    if (parser.isSet(stillOption) && !lastKept.isNull()) {
        const QStringList box = parser.value(stillBoxOption).split(QLatin1Char(','));
        const QImage part = box.size() == 4 ? lastKept.copy(box.at(0).toInt(), box.at(1).toInt(),
                                                            box.at(2).toInt(), box.at(3).toInt())
                                            : lastKept;
        const QImage small = part.scaledToWidth(480, Qt::SmoothTransformation)
                                 .convertToFormat(QImage::Format_RGB32);
        const QString file = parser.value(stillOption);
        QDir().mkpath(QFileInfo(file).absolutePath());
        if (!small.save(file, "JPG", 88)) {
            out() << "could not write " << file << "\n";
            return 1;
        }
        out() << "wrote the still to " << file << "\n";
    }

    if (playingTrack) {
        QFile file(where.filePath(QStringLiteral("track.csv")));
        if (file.open(QIODevice::WriteOnly | QIODevice::Text)) {
            for (const QByteArray& line : played) {
                file.write(line);
                file.write("\n");
            }
        }

        QFile parts(where.filePath(QStringLiteral("sections.csv")));
        if (parts.open(QIODevice::WriteOnly | QIODevice::Text)) {
            parts.write("section,fromMs,toMs\n");

            const QList<lw::tools::Part> all = lw::tools::TestTrack::parts();
            for (int which = 0; which < all.size(); ++which) {
                parts.write(lw::tools::nameOfSection(all.at(which).section).toUtf8());
                parts.write(",");
                parts.write(QByteArray::number(lw::tools::TestTrack::startOfMs(which)));
                parts.write(",");
                parts.write(QByteArray::number(lw::tools::TestTrack::startOfMs(which + 1)));
                parts.write("\n");
            }
        }

        out() << "played " << (lw::tools::TestTrack::lengthMs() / 1000.0) << " s of test track at "
              << (track.volume() * 100.0) << "% volume; "
              << "wrote " << file.fileName() << "\n";
    }

    if (clicking) {
        QFile file(where.filePath(QStringLiteral("timing.csv")));
        if (file.open(QIODevice::WriteOnly | QIODevice::Text)) {
            for (const QByteArray& line : timing) {
                file.write(line);
                file.write("\n");
            }
        }

        out() << "clicked " << clickedOn.size() << " times at " << rhythm.bpm() << " bpm; wrote "
              << file.fileName() << "\n";
    }

    // The first few are the pipelines being built, which is not what a
    // frame costs once it is running.
    if (took.size() > 30) {
        QList<qint64> steady = took.mid(30);
        std::sort(steady.begin(), steady.end());

        const auto at = [&steady](double share) {
            return steady.at(qBound<qsizetype>(
                0, static_cast<qsizetype>(steady.size() * share), steady.size() - 1));
        };

        out() << "frame times over " << steady.size() << " frames: median " << at(0.5)
              << " us, p99 " << at(0.99) << " us, worst " << steady.last() << " us\n";

        if (!onTheCard.isEmpty()) {
            std::sort(onTheCard.begin(), onTheCard.end());
            out() << "the card took: median " << onTheCard.at(onTheCard.size() / 2) << " us, p99 "
                  << onTheCard.at(onTheCard.size() * 99 / 100) << " us, worst " << onTheCard.last()
                  << " us, on " << rhi->driverInfo().deviceName << "\n";
            // It is heard of a frame or two after the one it was.
            out() << "over 4 ms on the card, as frame:us: " << longOnTheCard.join(QLatin1Char(' '))
                  << "\n";
        }

        if (drawsScreen) {
            QStringList slow;
            for (qsizetype i = 30; i < took.size(); ++i) {
                if (took.at(i) + thought.at(i) > 3000) {
                    slow.append(QStringLiteral("%1:%2+%3").arg(i).arg(thought.at(i)).arg(took.at(i)));
                }
            }
            out() << "frames over 3 ms, as frame:working out+drawing in us: " << slow.join(QLatin1Char(' '))
                  << "\n";
        }
    }

    out().flush();

    return 0;
}
