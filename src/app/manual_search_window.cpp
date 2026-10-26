#include "app/manual_search_window.h"

#include "core/status_event.h"
#include "lyrics/lrclib_client.h"

#include <QLoggingCategory>
#include <QQmlContext>
#include <QQuickView>
#include <QUrl>

namespace lw::app {
namespace {

Q_LOGGING_CATEGORY(logSearch, "lw.app.search")

}  // namespace

ManualSearchWindow::ManualSearchWindow(lyrics::LrclibClient& client, QObject* parent)
    : QObject(parent), m_client(client) {
    connect(&m_client,
            &lyrics::LrclibClient::searchFinished,
            this,
            [this](quint64 requestId, const QList<lyrics::LrclibCandidate>& candidates) {
                if (requestId != m_currentSearchId) {
                    return;  // an answer to a search the user has moved on from
                }

                setSearching(false);
                m_results.setCandidates(candidates);

                setMessage(m_results.rowCount() == 0
                               ? QStringLiteral("Nothing found. Try the artist and the title, "
                                                "or fewer words.")
                               : QString{});
            });

    connect(&m_client,
            &lyrics::LrclibClient::searchFailed,
            this,
            [this](quint64 requestId, const core::StatusEvent& status) {
                if (requestId != m_currentSearchId) {
                    return;
                }

                setSearching(false);
                m_results.clear();
                setMessage(
                    QStringLiteral("Could not reach the lyrics service. %1").arg(status.detail));
            });
}

ManualSearchWindow::~ManualSearchWindow() = default;

void ManualSearchWindow::showFor(const core::TrackInfo& track) {
    m_track = track;
    m_results.setReferenceDurationMs(track.durationMs);
    emit trackChanged();

    if (!m_window) {
        m_window = std::make_unique<QQuickView>();
        m_window->setTitle(QStringLiteral("Find lyrics"));
        m_window->setResizeMode(QQuickView::SizeRootObjectToView);
        m_window->resize(620, 620);
        m_window->setMinimumSize(QSize(460, 420));

        m_window->rootContext()->setContextProperty(QStringLiteral("search"), this);
        m_window->setSource(QUrl(QStringLiteral("qrc:/lw/app/ManualSearchWindow.qml")));

        if (m_window->status() == QQuickView::Error) {
            qCWarning(logSearch) << "the search window could not be loaded";
            m_window.reset();
            return;
        }
    }

    // Filled in from what is playing: the user came here because that is the
    // song they want, and typing it again would be busywork.
    if (!track.isEmpty()) {
        const QString suggestion = track.artist.isEmpty()
                                       ? track.title
                                       : QStringLiteral("%1 %2").arg(track.artist, track.title);
        setQuery(suggestion);
        search();
    }

    m_window->show();
    m_window->raise();
    m_window->requestActivate();
}

QString ManualSearchWindow::query() const {
    return m_query;
}

void ManualSearchWindow::setQuery(const QString& query) {
    if (m_query == query) {
        return;
    }

    m_query = query;
    emit queryChanged();
}

QString ManualSearchWindow::trackSummary() const {
    if (m_track.isEmpty()) {
        return QStringLiteral("Nothing is playing");
    }

    if (m_track.artist.isEmpty()) {
        return m_track.title;
    }

    return QStringLiteral("%1 — %2").arg(m_track.title, m_track.artist);
}

bool ManualSearchWindow::isSearching() const {
    return m_searching;
}

QString ManualSearchWindow::message() const {
    return m_message;
}

SearchModel* ManualSearchWindow::results() {
    return &m_results;
}

void ManualSearchWindow::search() {
    if (m_currentSearchId != 0) {
        m_client.cancelSearch(m_currentSearchId);
    }

    if (m_query.trimmed().isEmpty()) {
        m_results.clear();
        setMessage(QStringLiteral("Type something to search for."));
        return;
    }

    m_currentSearchId = m_nextSearchId++;
    setMessage(QString{});
    setSearching(true);

    m_client.search(m_currentSearchId, m_query);
}

void ManualSearchWindow::choose(int row) {
    const core::LyricsResult result = m_results.resultAt(row);
    if (!result.found()) {
        return;
    }

    if (m_track.isEmpty()) {
        // There is nothing to remember it against: a chosen version is kept
        // for a track, and without one it would belong to nothing.
        setMessage(QStringLiteral("Nothing is playing, so there is no song to keep this for."));
        return;
    }

    qCInfo(logSearch) << "a version was chosen by hand for" << m_track.title;
    emit versionChosen(m_track, result);

    if (m_window) {
        m_window->hide();
    }
}

void ManualSearchWindow::setSearching(bool searching) {
    if (m_searching == searching) {
        return;
    }

    m_searching = searching;
    emit searchingChanged();
}

void ManualSearchWindow::setMessage(const QString& message) {
    if (m_message == message) {
        return;
    }

    m_message = message;
    emit messageChanged();
}

}  // namespace lw::app
