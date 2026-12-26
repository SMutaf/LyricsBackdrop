#include "app/picture_maker.h"

#include "audio/simulated_rhythm_source.h"
#include "core/i_clock.h"
#include "state/in_process_state_source.h"
#include "state/lyrics_state_publisher.h"
#include "view/ink_item.h"
#include "view/lyrics_view_model.h"
#include "view/qml_types.h"

#include <QLoggingCategory>
#include <QQmlComponent>
#include <QQmlEngine>
#include <QQmlProperty>
#include <QQuickItem>
#include <QQuickRenderControl>
#include <QQuickRenderTarget>
#include <QQuickWindow>
#include <QTime>

#include <rhi/qrhi.h>

#include <algorithm>
#include <cmath>

namespace lw::app {
namespace {

Q_LOGGING_CATEGORY(logPicture, "lw.app.picture")

// How much of the scene is played before the picture: long enough for a theme
// to have filled out, and a moment after a beat, when what follows the music
// is up. A card alone needs only its meters filled.
constexpr int kSceneMs = 3060;
constexpr int kMetersMs = 1530;
constexpr int kStepMs = 34;

// A screen is led into its line from just before it.
constexpr int kBeforeTheLineMs = 300;

// How long what moves by itself is left to come to rest: longer the first
// time, when everything is new.
constexpr int kFirstSettleMs = 420;
constexpr int kSettleMs = 160;

// Pictures that have not been read by then are drawn without.
constexpr int kPatienceMs = 4000;

// How long at a time is spent on it before the window has its turn.
constexpr int kTurnMs = 12;

// Stands where it is put.
class HeldClock final : public core::IClock {
public:
    [[nodiscard]] qint64 nowMs() const override {
        return m_ms;
    }
    void moveOn(qint64 ms) {
        m_ms += ms;
    }

private:
    qint64 m_ms = 0;
};

[[nodiscard]] bool drawsOnTheProcessor() {
    return QQuickWindow::sceneGraphBackend() == QLatin1String("software") ||
           QQuickWindow::graphicsApi() == QSGRendererInterface::Software;
}

template<typename Do>
void forEachItem(QQuickItem* item, const Do& act) {
    act(item);
    const QList<QQuickItem*> children = item->childItems();
    for (QQuickItem* child : children) {
        forEachItem(child, act);
    }
}

}  // namespace

QSize PictureMaker::Scene::pixels() const {
    return (QSizeF(units) * ratio).toSize();
}

// All that a picture is made with, in the order it can be taken down in from
// the bottom up.
struct PictureMaker::Stage {
    state::LyricsStatePublisher publisher;
    state::InProcessStateSource source{publisher};
    view::LyricsViewModel model{source};
    audio::SimulatedRhythmSource rhythm;
    HeldClock clock;

    QQuickRenderControl control;
    std::unique_ptr<QQuickWindow> window;

    // Where it is drawn: on the graphics card, or by the processor where
    // there is none.
    bool onTheProcessor = false;
    QImage canvas;
    std::unique_ptr<QRhiTexture> texture;
    std::unique_ptr<QRhiRenderBuffer> depth;
    std::unique_ptr<QRhiTextureRenderTarget> target;
    std::unique_ptr<QRhiRenderPassDescriptor> pass;

    QQmlEngine engine;
    std::unique_ptr<QObject> made;
    QQuickItem* view = nullptr;
};

PictureMaker::PictureMaker(QObject* parent) : QObject(parent) {
    m_working.setInterval(4);
    connect(&m_working, &QTimer::timeout, this, &PictureMaker::work);
}

PictureMaker::~PictureMaker() = default;

bool PictureMaker::isDrawing() const {
    return m_working.isActive();
}

bool PictureMaker::sameButForTheLine(const Scene& scene) const {
    if (m_stage == nullptr) {
        return false;
    }

    state::LyricsState now = scene.state;
    now.activeLineIndex = m_scene.state.activeLineIndex;
    now.positionMs = m_scene.state.positionMs;
    return now == m_scene.state && scene.wallpaper == m_scene.wallpaper &&
           scene.desktopColor == m_scene.desktopColor && scene.screen == m_scene.screen &&
           scene.screenOptions == m_scene.screenOptions && scene.units == m_scene.units &&
           qFuzzyCompare(scene.ratio, m_scene.ratio);
}

void PictureMaker::draw(const Scene& scene) {
    const bool another = !sameButForTheLine(scene);
    m_scene = scene;

    if (another && !build()) {
        giveUp();
        return;
    }

    apply();

    const bool screen = !m_scene.screen.isEmpty();
    if (screen) {
        m_leadMs = static_cast<int>(m_scene.state.positionMs - m_scene.lineStartMs) + kBeforeTheLineMs;
    } else if (another) {
        m_leadMs = m_stage->model.style()->elements().isEmpty() ? kMetersMs : kSceneMs;
    }
    m_settleMs = another ? kFirstSettleMs : kSettleMs;
    m_since.start();
    m_working.start();
}

bool PictureMaker::build() {
    // Before any QML that mentions them is read.
    view::registerQmlTypes();

    m_stage.reset();
    auto stage = std::make_unique<Stage>();
    const QSize pixels = m_scene.pixels();

    stage->model.setClock(&stage->clock);
    stage->model.setRhythmSource(&stage->rhythm);
    // The lines are to be where they belong and not on their way there. Only
    // the size a line grows to as it is sung is part of the look.
    stage->model.pinReduceMotion(false);
    stage->model.setDesktopColor(m_scene.desktopColor);
    stage->model.setWallpaperUrl(m_scene.wallpaper);
    stage->model.setAvailableArea(QRectF(QPointF(0, 0), m_scene.units));

    stage->window = std::make_unique<QQuickWindow>(&stage->control);
    stage->window->setGeometry(QRect(QPoint(0, 0), m_scene.units));
    stage->window->setColor(Qt::black);

    stage->onTheProcessor = drawsOnTheProcessor();
    if (stage->onTheProcessor) {
        stage->canvas = QImage(pixels, QImage::Format_RGB32);
        stage->canvas.fill(Qt::black);
        // What is painted on it is scaled by the image's own word for how
        // many of its pixels make one, and not by the target's.
        stage->canvas.setDevicePixelRatio(m_scene.ratio);
        QQuickRenderTarget target = QQuickRenderTarget::fromPaintDevice(&stage->canvas);
        target.setDevicePixelRatio(m_scene.ratio);
        stage->window->setRenderTarget(target);
    } else {
        if (!stage->control.initialize()) {
            qCWarning(logPicture) << "there is no graphics device to draw with";
            return false;
        }

        QRhi* rhi = stage->control.rhi();
        stage->texture.reset(rhi->newTexture(
            QRhiTexture::RGBA8, pixels, 1, QRhiTexture::RenderTarget | QRhiTexture::UsedAsTransferSource));
        // With depth, as a window has: solid items are drawn front to back,
        // and without it what is behind is painted over them.
        stage->depth.reset(rhi->newRenderBuffer(QRhiRenderBuffer::DepthStencil, pixels, 1));
        if (!stage->texture->create() || !stage->depth->create()) {
            qCWarning(logPicture) << "there is no room on the graphics device for" << pixels;
            return false;
        }

        QRhiTextureRenderTargetDescription described({stage->texture.get()});
        described.setDepthStencilBuffer(stage->depth.get());
        stage->target.reset(rhi->newTextureRenderTarget(described));
        stage->pass.reset(stage->target->newCompatibleRenderPassDescriptor());
        stage->target->setRenderPassDescriptor(stage->pass.get());
        if (!stage->target->create()) {
            qCWarning(logPicture) << "the picture could not be set up on the graphics device";
            return false;
        }

        QQuickRenderTarget target = QQuickRenderTarget::fromRhiRenderTarget(stage->target.get());
        target.setDevicePixelRatio(m_scene.ratio);
        stage->window->setRenderTarget(target);
    }

    m_stage = std::move(stage);

    // The state before the view, so that nothing is seen changing into it.
    apply();

    const bool screen = !m_scene.screen.isEmpty();
    QVariantMap first{
        {QStringLiteral("lyrics"), QVariant::fromValue(static_cast<QObject*>(&m_stage->model))},
        {QStringLiteral("width"), m_scene.units.width()},
        {QStringLiteral("height"), m_scene.units.height()},
        {QStringLiteral("posed"), true},
    };
    if (screen) {
        const QTime now = QTime::currentTime();
        first.insert(QStringLiteral("look"), m_scene.screen);
        first.insert(QStringLiteral("options"), m_scene.screenOptions);
        first.insert(QStringLiteral("sharpness"), m_scene.ratio);
        first.insert(QStringLiteral("running"), false);
        first.insert(QStringLiteral("pinnedTime"),
                     QVariantMap{{QStringLiteral("h"), now.hour()},
                                 {QStringLiteral("m"), now.minute()},
                                 {QStringLiteral("s"), now.second()}});
    }

    QQmlComponent component(&m_stage->engine,
                            QUrl(screen ? QStringLiteral("qrc:/lw/view/ScreenView.qml")
                                        : QStringLiteral("qrc:/lw/view/LyricsView.qml")));
    m_stage->made.reset(component.createWithInitialProperties(first));
    m_stage->view = qobject_cast<QQuickItem*>(m_stage->made.get());
    if (m_stage->view == nullptr) {
        qCWarning(logPicture) << "the look could not be loaded:" << component.errorString();
        return false;
    }

    // The scene is moved on from here, and by nobody else. Written through
    // QQmlProperty, which takes the binding behind it away.
    if (auto* clock = m_stage->view->findChild<QObject*>(QStringLiteral("sceneClock"))) {
        QQmlProperty(clock, QStringLiteral("running")).write(false);
    }

    m_stage->view->setParentItem(m_stage->window->contentItem());

    m_stage->rhythm.setRunning(true);
    m_stage->rhythm.hold();
    m_stage->model.style()->advance(0.0);
    return true;
}

void PictureMaker::apply() {
    const state::LyricsState& wanted = m_scene.state;
    state::LyricsStatePublisher& publisher = m_stage->publisher;

    publisher.setTrack(wanted.track);
    publisher.setPlaybackState(wanted.playbackState);
    publisher.setStyle(wanted.style);
    publisher.setArtworkPath(wanted.artworkPath);
    publisher.setAccentColor(wanted.accentColor);
    publisher.setLyrics(wanted.document);
    publisher.setLyricsVisible(true);
    publisher.setDesktopVisible(true);

    // A screen is taken to its line from just before it, so that the line
    // comes in as it does when the song is played.
    publisher.setPositionMs(m_scene.screen.isEmpty() ? wanted.positionMs
                                                     : m_scene.lineStartMs - kBeforeTheLineMs);
    publisher.setActiveLineIndex(wanted.activeLineIndex);
}

void PictureMaker::stepOn(int elapsedMs) {
    m_stage->rhythm.advance(elapsedMs);

    if (!m_scene.screen.isEmpty()) {
        m_stage->clock.moveOn(elapsedMs);
        if (auto* song = m_stage->view->property("song").value<QObject*>()) {
            QMetaObject::invokeMethod(song, "advance", Q_ARG(QVariant, elapsedMs / 1000.0));
        }
        return;
    }

    if (!m_stage->model.style()->isMoving()) {
        return;
    }
    m_stage->model.style()->advance(elapsedMs);

    // Each picture of the ink is drawn over the one before it, so that none
    // of them can be left out.
    forEachItem(m_stage->view, [elapsedMs](QQuickItem* item) {
        if (auto* ink = qobject_cast<view::InkItem*>(item)) {
            ink->setStepMs(elapsedMs);
        }
    });
    render(false);
}

void PictureMaker::work() {
    QElapsedTimer turn;
    turn.start();

    while (m_leadMs > 0) {
        const int step = std::min(kStepMs, m_leadMs);
        m_leadMs -= step;
        stepOn(step);
        if (m_leadMs <= 0) {
            m_since.start();
        }
        if (turn.elapsed() >= kTurnMs) {
            return;
        }
    }

    // Drawn meanwhile, because some things are only read or measured once
    // they are to be drawn.
    render(false);
    const qint64 waited = m_since.elapsed();
    if (waited < m_settleMs || (stillLoading() && waited < kPatienceMs)) {
        return;
    }

    m_working.stop();
    const QImage picture = render(true);
    if (picture.isNull()) {
        giveUp();
        return;
    }
    emit drawn(picture);
}

bool PictureMaker::stillLoading() const {
    bool loading = false;
    forEachItem(m_stage->window->contentItem(), [&loading](QQuickItem* item) {
        // An image's own word for it, in the order QML has them: nothing,
        // ready, loading, error.
        constexpr int reading = 2;
        loading = loading || (item->inherits("QQuickImageBase") && item->property("status").toInt() == reading);
    });
    return loading;
}

QImage PictureMaker::render(bool keep) {
    Stage& stage = *m_stage;
    stage.control.polishItems();

    if (stage.onTheProcessor) {
        stage.control.sync();
        stage.control.render();
        QImage picture = keep ? stage.canvas.copy() : QImage{};
        picture.setDevicePixelRatio(1.0);
        return picture;
    }

    stage.control.beginFrame();
    stage.control.sync();
    stage.control.render();

    QRhiReadbackResult result;
    if (keep) {
        QRhiResourceUpdateBatch* batch = stage.control.rhi()->nextResourceUpdateBatch();
        batch->readBackTexture(QRhiReadbackDescription(stage.texture.get()), &result);
        stage.control.commandBuffer()->resourceUpdate(batch);
    }
    // Ending the frame is what hands the work over: what was asked for is
    // there after this and not before.
    stage.control.endFrame();
    if (!keep) {
        return {};
    }

    const QSize size = result.pixelSize;
    if (size.isEmpty() || result.data.size() < qsizetype(size.width()) * size.height() * 4) {
        return {};
    }
    const QImage read(reinterpret_cast<const uchar*>(result.data.constData()),
                      size.width(),
                      size.height(),
                      QImage::Format_RGBX8888);
    const QImage picture = read.convertToFormat(QImage::Format_RGB32);
    return stage.control.rhi()->isYUpInFramebuffer() ? picture.mirrored() : picture;
}

void PictureMaker::giveUp() {
    m_working.stop();
    m_stage.reset();
    emit failed();
}

}  // namespace lw::app
