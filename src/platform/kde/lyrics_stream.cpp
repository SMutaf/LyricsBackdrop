#include "platform/kde/lyrics_stream.h"

#include "state/local_socket_state_server.h"
#include "state/local_socket_state_source.h"
#include "view/qml_types.h"

#include <QLoggingCategory>

namespace lw::kde {
namespace {

Q_LOGGING_CATEGORY(logPlugin, "lw.kde.plugin")

}  // namespace

LyricsStream::LyricsStream(QObject* parent)
    : QObject(parent), m_source(std::make_unique<state::LocalSocketStateSource>()),
      m_model(std::make_unique<view::LyricsViewModel>(*m_source)) {
    // The view draws its strings with a type of its own, and the shell's
    // engine has to know about it before it reads the view's QML.
    view::registerQmlTypes();

    connect(m_source.get(),
            &state::ILyricsStateSource::connectedChanged,
            this,
            &LyricsStream::connectedChanged);

    connect(m_source.get(),
            &state::LocalSocketStateSource::protocolMismatch,
            this,
            [](int theirs, int ours) {
                // The plugin is installed once and the application is updated
                // separately, so the two can disagree. Saying so is more use
                // than drawing something meant for a different version.
                qCWarning(logPlugin)
                    << "the application speaks protocol version" << theirs
                    << "and this plugin speaks" << ours << "; reinstall the plugin to match";
            });

    // The name the application serves on by default, so the plugin works with
    // nothing configured.
    setSocketName(state::LocalSocketStateServer::defaultSocketName());
}

LyricsStream::~LyricsStream() = default;

QString LyricsStream::socketName() const {
    return m_socketName;
}

void LyricsStream::setSocketName(const QString& socketName) {
    if (m_socketName == socketName || socketName.isEmpty()) {
        return;
    }

    m_socketName = socketName;
    m_source->start(m_socketName);
    emit socketNameChanged();
}

view::LyricsViewModel* LyricsStream::lyrics() {
    return m_model.get();
}

bool LyricsStream::isConnected() const {
    return m_source->isConnected();
}

QUrl LyricsStream::wallpaperUrl() const {
    return m_model->wallpaperUrl();
}

void LyricsStream::setWallpaperUrl(const QUrl& url) {
    if (m_model->wallpaperUrl() == url) {
        return;
    }

    m_model->setWallpaperUrl(url);
    emit wallpaperUrlChanged();
}

}  // namespace lw::kde
