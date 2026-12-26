#include "app/share_window.h"

#include "app/main_window.h"
#include "app/settings.h"
#include "platform/i_global_hotkey.h"
#include "state/lyrics_state_publisher.h"

#include <QGuiApplication>
#include <QLoggingCategory>
#include <QQmlContext>
#include <QQmlEngine>
#include <QQuickImageProvider>
#include <QQuickItem>
#include <QQuickView>
#include <QRect>
#include <QSize>

namespace lw::app {
namespace {

Q_LOGGING_CATEGORY(logShareWindow, "lw.app.share")

constexpr QSize kSize(1040, 720);
constexpr QSize kLeast(760, 540);

// Hands the window the picture as it is.
class PictureProvider final : public QQuickImageProvider {
public:
    explicit PictureProvider(const SharePicture* picture)
        : QQuickImageProvider(QQuickImageProvider::Image), m_picture(picture) {}

    QImage requestImage(const QString& id, QSize* size, const QSize& requestedSize) override {
        Q_UNUSED(id)
        Q_UNUSED(requestedSize)

        QImage picture = m_picture != nullptr ? m_picture->picture() : QImage{};
        if (size != nullptr) {
            *size = picture.size();
        }
        return picture;
    }

private:
    QPointer<const SharePicture> m_picture;
};

}  // namespace

ShareWindow::ShareWindow(const state::LyricsStatePublisher& live,
                         Settings& settings,
                         std::unique_ptr<platform::IGlobalHotkey> key,
                         QObject* parent)
    : QObject(parent), m_live(live), m_settings(settings), m_key(std::move(key)) {
    connect(&m_key, &ChosenKey::pressed, this, &ShareWindow::show);
    connect(&m_key, &ChosenKey::worksChanged, this, &ShareWindow::keyWorksChanged);
    connect(&m_key, &ChosenKey::choosingChanged, this, &ShareWindow::choosingKeyChanged);
    connect(&m_settings, &Settings::changed, this, [this] { m_key.follow(m_settings.shareKey()); });
    m_key.follow(m_settings.shareKey());

    // A cover comes small and is made large a little later.
    connect(&m_live,
            &state::LyricsStatePublisher::fieldChanged,
            this,
            [this](state::StateField field, const state::LyricsState& state) {
                if (m_window && field == state::StateField::Artwork) {
                    m_picture->takeCover(state);
                }
            });
}

ShareWindow::~ShareWindow() = default;

bool ShareWindow::isOpen() const {
    return m_window != nullptr;
}

bool ShareWindow::keyWorks() const {
    return m_key.works();
}

bool ShareWindow::hasKeys() const {
    return m_key.canBeHeard();
}

bool ShareWindow::isChoosingKey() const {
    return m_key.isChoosing();
}

void ShareWindow::setChoosingKey(bool choosing) {
    m_key.setChoosing(choosing);
}

SharePicture* ShareWindow::picture() const {
    return m_picture.get();
}

void ShareWindow::setScreen(QScreen* screen) {
    m_screen = screen;
}

void ShareWindow::setGround(const QUrl& wallpaper, const QColor& desktopColor) {
    m_wallpaper = wallpaper;
    m_desktopColor = desktopColor;
}

void ShareWindow::setFullScreen(bool on) {
    m_fullScreen = on;
}

void ShareWindow::show() {
    open(m_fullScreen);
}

void ShareWindow::showScreen() {
    open(true);
}

void ShareWindow::open(bool screen) {
    const QScreen* display = m_screen != nullptr ? m_screen.data() : QGuiApplication::primaryScreen();
    if (display == nullptr) {
        return;
    }

    if (!m_picture) {
        m_picture = std::make_unique<SharePicture>(m_settings);
    }
    m_picture->take(m_live.state(),
                    m_wallpaper,
                    m_desktopColor,
                    display->geometry().size(),
                    screen ? m_settings.screenLook() : QString{});

    if (!m_window) {
        auto window = std::make_unique<QQuickView>();
        window->setTitle(QStringLiteral("Share a picture"));
        window->setResizeMode(QQuickView::SizeRootObjectToView);

        const QRect room = display->availableGeometry();
        const QSize inside = room.size() - QSize(16, 40);
        const QSize size = MainWindow::fitting(kSize, inside);
        window->setMinimumSize(MainWindow::fitting(kLeast, inside));
        window->resize(size);
        window->setPosition(room.x() + (room.width() - size.width()) / 2,
                            room.y() + (room.height() - size.height() - 40) / 2 + 32);

        window->engine()->addImageProvider(QStringLiteral("shared"), new PictureProvider(m_picture.get()));
        window->rootContext()->setContextProperty(QStringLiteral("settings"), &m_settings);
        window->rootContext()->setContextProperty(QStringLiteral("shared"), m_picture.get());
        window->setSource(QUrl(QStringLiteral("qrc:/lw/app/ShareWindow.qml")));

        if (window->status() == QQuickView::Error || window->rootObject() == nullptr) {
            qCWarning(logShareWindow) << "the window could not be loaded";
            return;
        }

        // Queued, because it is asked for from inside the window it closes.
        connect(window->rootObject(),
                SIGNAL(closeRequested()),
                this,
                SLOT(close()),
                Qt::QueuedConnection);
        connect(window.get(), &QWindow::visibleChanged, this, [this](bool visible) {
            if (!visible) {
                close();
            }
        });

        m_window = std::move(window);
        emit openChanged();
    }

    m_window->show();
    m_window->raise();
    m_window->requestActivate();
}

void ShareWindow::close() {
    if (!m_window) {
        return;
    }

    // Let go first, so that its going out of sight does not come back here.
    QQuickView* window = m_window.release();
    window->disconnect(this);
    window->hide();

    // What the window shows goes after the window.
    connect(window, &QObject::destroyed, m_picture.get(), &QObject::deleteLater);
    m_picture.release();
    window->deleteLater();

    emit openChanged();
}

}  // namespace lw::app
