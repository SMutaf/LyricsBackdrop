#include "app/screen_window.h"

#include "app/settings.h"
#include "platform/i_global_hotkey.h"
#include "view/lyrics_view_model.h"
#include "view/qml_types.h"

#include <QColor>
#include <QElapsedTimer>
#include <QGuiApplication>
#include <QKeyCombination>
#include <QLoggingCategory>
#include <QQmlContext>
#include <QQuickItem>
#include <QQuickView>
#include <QUrl>
#include <QVariant>

namespace lw::app {
namespace {

Q_LOGGING_CATEGORY(logScreen, "lw.app.screen")

}  // namespace

ScreenWindow::ScreenWindow(view::LyricsViewModel& model,
                           Settings& settings,
                           std::unique_ptr<platform::IGlobalHotkey> key,
                           QObject* parent)
    : QObject(parent), m_model(model), m_settings(settings), m_key(std::move(key)) {
    if (m_key) {
        connect(m_key.get(), &platform::IGlobalHotkey::pressed, this, &ScreenWindow::toggle);
    }
    connect(&m_settings, &Settings::changed, this, &ScreenWindow::followSettings);
    listen();
}

ScreenWindow::~ScreenWindow() {
    if (m_awake) {
        platform::keepDisplayAwake(false);
    }
}

bool ScreenWindow::isOpen() const {
    return m_window != nullptr;
}

bool ScreenWindow::keyWorks() const {
    return m_keyWorks;
}

bool ScreenWindow::hasKeys() const {
    return m_key != nullptr;
}

bool ScreenWindow::isChoosingKey() const {
    return m_choosingKey;
}

void ScreenWindow::setChoosingKey(bool choosing) {
    if (m_choosingKey == choosing) {
        return;
    }

    m_choosingKey = choosing;
    listen();
    emit choosingKeyChanged();
}

void ScreenWindow::setScreen(QScreen* screen) {
    m_screen = screen;
}

void ScreenWindow::setPlaying(bool playing) {
    m_playing = playing;
    considerDisplay();
}

void ScreenWindow::show() {
    if (m_window) {
        // Behind something the user went to since: brought back to the front.
        m_window->raise();
        m_window->requestActivate();
        return;
    }

    QElapsedTimer taking;
    taking.start();

    // Before any QML that mentions them is read.
    view::registerQmlTypes();

    QScreen* screen = m_screen != nullptr ? m_screen.data() : QGuiApplication::primaryScreen();
    if (screen == nullptr) {
        return;
    }

    auto window = std::make_unique<QQuickView>();
    window->setTitle(QStringLiteral("lyrics-wallpaper"));
    window->setResizeMode(QQuickView::SizeRootObjectToView);
    window->setColor(QColor(Qt::black));
    window->setFlags(Qt::Window | Qt::FramelessWindowHint);
    window->setScreen(screen);
    window->setGeometry(screen->geometry());

    window->rootContext()->setContextProperty(QStringLiteral("settings"), &m_settings);
    window->setInitialProperties({{QStringLiteral("lyrics"), QVariant::fromValue(&m_model)},
                                  {QStringLiteral("greeting"), !m_greeted}});
    window->setSource(QUrl(QStringLiteral("qrc:/lw/app/ScreenShow.qml")));

    if (window->status() == QQuickView::Error || window->rootObject() == nullptr) {
        qCWarning(logScreen) << "the screen could not be loaded";
        return;
    }

    // Queued, because it is asked for from inside the window it closes.
    connect(window->rootObject(),
            SIGNAL(closeRequested()),
            this,
            SLOT(close()),
            Qt::QueuedConnection);

    // Closed some other way, such as Alt+F4.
    connect(window.get(), &QWindow::visibleChanged, this, [this](bool visible) {
        if (!visible) {
            close();
        }
    });

    m_window = std::move(window);
    m_window->showFullScreen();
    m_window->raise();
    m_window->requestActivate();
    m_greeted = true;

    qCInfo(logScreen) << "the screen" << m_settings.screenLook() << "opened in" << taking.elapsed()
                      << "ms";

    considerDisplay();
    emit openChanged();
}

void ScreenWindow::close() {
    if (!m_window) {
        return;
    }

    // Let go first, so that its going out of sight does not come back here.
    QQuickView* window = m_window.release();
    window->disconnect(this);
    window->hide();
    window->deleteLater();

    considerDisplay();
    emit openChanged();
}

void ScreenWindow::toggle() {
    if (!m_window) {
        show();
        return;
    }

    // On the only display, a window in front of it means it cannot be seen,
    // and the key is pressed to see it. With another display to work on, it
    // is in sight and the key puts it away.
    if (!m_window->isActive() && QGuiApplication::screens().size() == 1) {
        show();
        return;
    }
    close();
}

QString ScreenWindow::keyFor(int key, int modifiers) {
    const auto pressed = static_cast<Qt::Key>(key);
    switch (pressed) {
    case Qt::Key_unknown:
    case Qt::Key_Control:
    case Qt::Key_Shift:
    case Qt::Key_Alt:
    case Qt::Key_AltGr:
    case Qt::Key_Meta:
    case Qt::Key_CapsLock:
    case Qt::Key_NumLock:
    case Qt::Key_Escape:
    case Qt::Key_Tab:
    case Qt::Key_Backtab:
    case Qt::Key_Return:
    case Qt::Key_Enter:
    case Qt::Key_Backspace:
        return {};
    default:
        break;
    }

    const Qt::KeyboardModifiers with =
        Qt::KeyboardModifiers(modifiers) & (Qt::ControlModifier | Qt::AltModifier
                                            | Qt::ShiftModifier | Qt::MetaModifier);
    const bool alone = (pressed >= Qt::Key_F1 && pressed <= Qt::Key_F24)
                       || pressed == Qt::Key_Pause || pressed == Qt::Key_ScrollLock;
    if (!alone && !(with & (Qt::ControlModifier | Qt::AltModifier | Qt::MetaModifier))) {
        return {};
    }

    return QKeySequence(QKeyCombination(with, pressed)).toString(QKeySequence::PortableText);
}

void ScreenWindow::followSettings() {
    if (m_settings.screenKey() != m_listeningFor) {
        listen();
    }
}

void ScreenWindow::listen() {
    const bool another = m_settings.screenKey() != m_listeningFor;
    m_listeningFor = m_settings.screenKey();

    bool works = false;
    if (m_key) {
        const QKeySequence wanted =
            m_choosingKey ? QKeySequence{}
                          : QKeySequence::fromString(m_listeningFor, QKeySequence::PortableText);
        works = m_key->setKey(wanted) && !wanted.isEmpty();
    }

    if (works != m_keyWorks || another) {
        m_keyWorks = works;
        emit keyWorksChanged();
    }
}

void ScreenWindow::considerDisplay() {
    const bool wanted = m_window != nullptr && m_playing;
    if (wanted == m_awake) {
        return;
    }

    m_awake = wanted;
    platform::keepDisplayAwake(wanted);
}

}  // namespace lw::app
