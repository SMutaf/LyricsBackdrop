#pragma once

#include "app/search_model.h"
#include "core/lyrics_result.h"
#include "core/track_info.h"

#include <QObject>
#include <QString>
#include <QtGlobal>

#include <memory>

class QQuickView;

namespace lw::lyrics {
class LrclibClient;
}  // namespace lw::lyrics

namespace lw::app {

// Searching for lyrics by hand, and choosing between versions.
//
// Two complaints lead here and they are the same one: nothing was found, or
// what was found is wrong. Both end in the user picking a version themselves,
// and that choice is kept for good, so the song is never got wrong twice.
class ManualSearchWindow : public QObject {
    Q_OBJECT

    Q_PROPERTY(QString query READ query WRITE setQuery NOTIFY queryChanged)
    Q_PROPERTY(QString trackSummary READ trackSummary NOTIFY trackChanged)
    Q_PROPERTY(bool searching READ isSearching NOTIFY searchingChanged)
    Q_PROPERTY(QString message READ message NOTIFY messageChanged)
    Q_PROPERTY(lw::app::SearchModel* results READ results CONSTANT)

public:
    // The client must outlive this window.
    explicit ManualSearchWindow(lyrics::LrclibClient& client, QObject* parent = nullptr);
    ~ManualSearchWindow() override;

    // Opens it for a track, with the search already filled in from what is
    // playing: the user came here because that is the song they want.
    void showFor(const core::TrackInfo& track);

    [[nodiscard]] QString query() const;
    void setQuery(const QString& query);

    [[nodiscard]] QString trackSummary() const;
    [[nodiscard]] bool isSearching() const;
    [[nodiscard]] QString message() const;
    [[nodiscard]] SearchModel* results();

    Q_INVOKABLE void search();
    Q_INVOKABLE void choose(int row);

signals:
    void queryChanged();
    void trackChanged();
    void searchingChanged();
    void messageChanged();

    // The user picked a version. The application stores it for this track and
    // puts it on screen at once.
    void versionChosen(const lw::core::TrackInfo& track, const lw::core::LyricsResult& result);

private:
    void setSearching(bool searching);
    void setMessage(const QString& message);

    lyrics::LrclibClient& m_client;
    SearchModel m_results;
    std::unique_ptr<QQuickView> m_window;

    core::TrackInfo m_track;
    QString m_query;
    QString m_message;
    bool m_searching = false;

    quint64 m_nextSearchId = 1;
    quint64 m_currentSearchId = 0;
};

}  // namespace lw::app
