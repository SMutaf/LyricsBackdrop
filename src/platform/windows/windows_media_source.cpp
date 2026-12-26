#include "platform/windows/windows_media_source.h"

#include "core/enums.h"
#include "core/heard_song.h"
#include "core/i_clock.h"
#include "core/track_debouncer.h"
#include "core/track_info.h"
#include "platform/player_selector.h"

#include <QByteArray>
#include <QHash>
#include <QLoggingCategory>
#include <QMetaObject>
#include <QString>
#include <QTimer>
#include <QtGlobal>

#include <algorithm>
#include <chrono>
#include <mutex>
#include <optional>
#include <string>
#include <utility>
#include <vector>

// The WinRT headers pull in windows.h, so they come last and the preprocessor
// noise windows.h brings with it is switched off in the build configuration.
#include <unknwn.h>
#include <shlobj.h>
#include <winrt/Windows.Foundation.h>
#include <winrt/Windows.Foundation.Collections.h>
#include <winrt/Windows.Media.Control.h>
#include <winrt/Windows.Storage.Streams.h>

namespace lw::platform {
namespace {

Q_LOGGING_CATEGORY(logMediaSource, "lw.platform.media")

using winrt::Windows::Foundation::AsyncStatus;
using winrt::Windows::Foundation::IAsyncOperation;
using winrt::Windows::Foundation::IAsyncOperationWithProgress;
using winrt::Windows::Media::Control::GlobalSystemMediaTransportControlsSession;
using winrt::Windows::Media::Control::GlobalSystemMediaTransportControlsSessionManager;
using winrt::Windows::Media::Control::GlobalSystemMediaTransportControlsSessionMediaProperties;
using winrt::Windows::Media::Control::GlobalSystemMediaTransportControlsSessionPlaybackStatus;
using winrt::Windows::Storage::Streams::Buffer;
using winrt::Windows::Storage::Streams::DataReader;
using winrt::Windows::Storage::Streams::IBuffer;
using winrt::Windows::Storage::Streams::InputStreamOptions;
using winrt::Windows::Storage::Streams::IRandomAccessStreamReference;
using winrt::Windows::Storage::Streams::IRandomAccessStreamWithContentType;

// Positions reported by Windows that are further than this from the moment the
// session last updated them are treated as unusable and ignored, because the
// extrapolation they would feed is meaningless.
constexpr qint64 kMaxSampleAgeMs = 60000;

// How long a player has to have said nothing to be asked from outside.
constexpr int kQuietMs = 400;

// A length that differs by less than this is the same one said more exactly, and
// no reason to look the song up again.
constexpr qint64 kSameLengthMs = 1000;

// Album art is a cover, not a photograph. Anything past this is not one, and
// reading it into memory on the strength of a number a player reported is not
// something to do without a limit.
constexpr uint32_t kMaxArtworkBytes = 8u * 1024u * 1024u;

QString toQString(const winrt::hstring& value) {
    return QString::fromWCharArray(value.c_str(), static_cast<qsizetype>(value.size()));
}

template<typename Duration>
qint64 toMs(const Duration& duration) {
    return std::chrono::duration_cast<std::chrono::milliseconds>(duration).count();
}

core::PlaybackState toPlaybackState(
    GlobalSystemMediaTransportControlsSessionPlaybackStatus status) {
    switch (status) {
    case GlobalSystemMediaTransportControlsSessionPlaybackStatus::Playing:
        return core::PlaybackState::Playing;
    case GlobalSystemMediaTransportControlsSessionPlaybackStatus::Paused:
        return core::PlaybackState::Paused;
    default:
        // Closed, Opened, Changing and Stopped all mean "nothing is playing
        // that we can follow".
        return core::PlaybackState::Stopped;
    }
}

// Where a player said its song is, as plain numbers.
struct Timeline {
    qint64 positionMs = 0;
    qint64 durationMs = 0;
    // How old the player's word was when it was read, and when that was.
    qint64 ageMs = 0;
    std::chrono::steady_clock::time_point readAt;
};

// What a session says of itself is kept by Windows in objects it replaces
// from threads of its own as the player speaks, with nothing to stop one being
// thrown away as another thread takes hold of it. Read from the application's
// thread after being told of a change, that ended the program now and then: a
// player speaks several times in a row when it starts, stops or leaves. So
// both of these are called by the thread Windows tells of the change on, which
// is the one that would replace them, and hand over numbers.
//
// A player on its way out has neither, and that is not an error either: what
// comes back is nothing, and nothing cannot be asked.
std::optional<Timeline> timelineOf(const GlobalSystemMediaTransportControlsSession& session) {
    try {
        const auto told = session ? session.GetTimelineProperties() : nullptr;
        if (!told) {
            return std::nullopt;
        }

        Timeline timeline;
        timeline.positionMs = toMs(told.Position());
        timeline.durationMs = std::max<qint64>(0, toMs(told.EndTime()) - toMs(told.StartTime()));

        // Windows records when the player last reported its position. The age
        // of that report is what makes the position usable without polling:
        // the core extrapolates from it.
        const auto lastUpdated = told.LastUpdatedTime();
        if (lastUpdated.time_since_epoch().count() > 0) {
            timeline.ageMs =
                std::clamp<qint64>(toMs(winrt::clock::now() - lastUpdated), 0, kMaxSampleAgeMs);
        }
        timeline.readAt = std::chrono::steady_clock::now();
        return timeline;
    } catch (const winrt::hresult_error&) {
        return std::nullopt;
    }
}

// What a player said it is doing.
struct Playback {
    core::PlaybackState state = core::PlaybackState::Stopped;
    // It is between two songs, which says nothing about whether it is playing:
    // no reason to turn to another player for a moment.
    bool changing = false;
};

std::optional<Playback> playbackOf(const GlobalSystemMediaTransportControlsSession& session) {
    try {
        const auto told = session ? session.GetPlaybackInfo() : nullptr;
        if (!told) {
            return std::nullopt;
        }
        const auto status = told.PlaybackStatus();
        return Playback{toPlaybackState(status),
                        status == GlobalSystemMediaTransportControlsSessionPlaybackStatus::Changing};
    } catch (const winrt::hresult_error&) {
        return std::nullopt;
    }
}

// What an application is called, from the id its player gives. The desktop
// knows most by the shortcut they were installed with; the others say little
// more than the name of their program.
QString nameOf(const QString& id) {
    static const QHash<QString, QString> known = {
        {QStringLiteral("308046B0AF4A39CB"), QStringLiteral("Firefox")},
        {QStringLiteral("AIMP.exe"), QStringLiteral("AIMP")},
        {QStringLiteral("vlc.exe"), QStringLiteral("VLC")},
    };
    const auto name = known.constFind(id);
    if (name != known.constEnd()) {
        return *name;
    }

    const std::wstring path = (QStringLiteral("shell:AppsFolder\\") + id).toStdWString();
    winrt::com_ptr<IShellItem> item;
    if (SUCCEEDED(SHCreateItemFromParsingName(path.c_str(), nullptr, IID_PPV_ARGS(item.put())))) {
        PWSTR shown = nullptr;
        if (SUCCEEDED(item->GetDisplayName(SIGDN_NORMALDISPLAY, &shown)) && shown != nullptr) {
            const QString called = QString::fromWCharArray(shown);
            CoTaskMemFree(shown);
            if (!called.isEmpty()) {
                return called;
            }
        }
    }

    QString program = id.section(QLatin1Char('\\'), -1);
    if (program.endsWith(QStringLiteral(".exe"), Qt::CaseInsensitive)) {
        program.chop(4);
    }
    if (!program.isEmpty()) {
        program[0] = program.at(0).toUpper();
    }
    return program.isEmpty() ? id : program;
}

// Qt initialises COM on the main thread before this code runs, which is why a
// changed-mode result is expected rather than an error. These APIs work from
// either apartment.
void initApartment() {
    try {
        winrt::init_apartment(winrt::apartment_type::multi_threaded);
    } catch (const winrt::hresult_error& error) {
        if (error.code() != RPC_E_CHANGED_MODE) {
            qCWarning(logMediaSource) << "COM initialisation failed:" << toQString(error.message());
        }
    }
}

// The hand-off from Windows thread pool threads to the thread that owns the
// media source.
//
// Handlers take the mutex, check whether the target is still there and queue
// their work. detach() clears the target under the same mutex, so once it has
// returned no handler can reach the object any more, and a handler that is
// half way through makes detach() wait for it.
class Bridge {
public:
    explicit Bridge(QObject* target) : m_target(target) {}

    void detach() {
        const std::lock_guard<std::mutex> lock(m_mutex);
        m_target = nullptr;
    }

    // Callable from any thread. The functor runs on the target's thread, or
    // not at all if the target is gone. Queued calls that are still waiting
    // when the target is destroyed are dropped by Qt.
    template<typename Functor>
    void post(Functor&& functor) {
        const std::lock_guard<std::mutex> lock(m_mutex);
        if (m_target == nullptr) {
            return;
        }
        QMetaObject::invokeMethod(m_target, std::forward<Functor>(functor), Qt::QueuedConnection);
    }

private:
    std::mutex m_mutex;
    QObject* m_target = nullptr;
};

}  // namespace

class WindowsMediaSource::Impl {
public:
    Impl(WindowsMediaSource& owner, const core::IClock& clock)
        : m_owner(owner), m_clock(clock), m_bridge(std::make_shared<Bridge>(&owner)) {
        QObject::connect(
            &m_debouncer,
            &core::TrackDebouncer::trackSettled,
            &m_owner,
            [this](const core::TrackInfo& track) {
                emit m_owner.trackChanged(track);

                // Whoever hears of a track starts it from nothing, and the
                // player says where it is only now and then -- a browser not
                // until it is paused or moved. So what it said while this
                // track was settling is said again.
                const auto place = heard().song.place();
                if (!track.isEmpty() && place) {
                    emit m_owner.positionUpdated(place->positionMs, place->sampledAtMs);
                }
            });

        // A length said anew without a new name to it: the song's own put
        // right, or the next song's before its name has come.
        m_lengthWait.setSingleShot(true);
        m_lengthWait.setInterval(static_cast<int>(core::HeardSong::kTogetherMs));
        QObject::connect(&m_lengthWait, &QTimer::timeout, &m_owner, [this] { submitTrack(); });
    }

    ~Impl() {
        // Nothing may reach this object once the destructor starts, so the
        // bridge is closed before the subscriptions are torn down.
        m_bridge->detach();
        stop();
    }

    Impl(const Impl&) = delete;
    Impl& operator=(const Impl&) = delete;
    Impl(Impl&&) = delete;
    Impl& operator=(Impl&&) = delete;

    void start() {
        if (m_running) {
            return;
        }
        m_running = true;

        initApartment();

        // Stopped and started again before the answer came, the first answer
        // is not this start's: taken too, there would be two of everything.
        const quint64 serial = ++m_startSerial;

        const auto bridge = m_bridge;
        try {
            GlobalSystemMediaTransportControlsSessionManager::RequestAsync().Completed(
                [bridge, serial,
                 this](const IAsyncOperation<GlobalSystemMediaTransportControlsSessionManager>&
                           operation,
                       AsyncStatus status) {
                    if (status != AsyncStatus::Completed) {
                        return;
                    }
                    GlobalSystemMediaTransportControlsSessionManager manager{nullptr};
                    try {
                        manager = operation.GetResults();
                    } catch (const winrt::hresult_error&) {
                        return;
                    }
                    bridge->post([this, serial, manager] {
                        if (serial == m_startSerial) {
                            adoptManager(manager);
                        }
                    });
                });
        } catch (const winrt::hresult_error& error) {
            qCWarning(logMediaSource) << "could not reach the system media session manager:"
                                      << toQString(error.message());
            m_running = false;
        }
    }

    void stop() {
        if (!m_running) {
            return;
        }
        m_running = false;

        if (m_manager && m_currentSessionToken) {
            m_manager.CurrentSessionChanged(m_currentSessionToken);
        }
        if (m_manager && m_sessionsToken) {
            m_manager.SessionsChanged(m_sessionsToken);
        }
        m_currentSessionToken = {};
        m_sessionsToken = {};
        m_manager = nullptr;

        for (const Player& player : m_players) {
            unlisten(player);
            m_selector.removePlayer(player.key);
        }
        m_players.clear();
        m_followed.clear();
        m_followedSerial = 0;
        ++m_readSerial;

        m_state = core::PlaybackState::Stopped;
        m_partialTrack = core::TrackInfo{};
        m_heard.clear();
        m_lengthWait.stop();
        m_debouncer.reset();
    }

    [[nodiscard]] bool isRunning() const {
        return m_running;
    }

    void setPreferredPlayer(const QString& id) {
        m_selector.setPreferredPlayer(id);
        follow();
    }

    void setIgnoredPlayers(const QStringList& ids) {
        if (m_selector.ignoredApplications() == ids) {
            return;
        }
        m_selector.setIgnoredApplications(ids);
        follow();
    }

    [[nodiscard]] QList<core::MediaPlayer> players() const {
        QList<core::MediaPlayer> found;
        for (const Player& player : m_players) {
            const core::PlaybackState state = m_selector.playerState(player.key);
            const auto same = std::find_if(found.begin(), found.end(), [&player](const auto& each) {
                return each.id == player.id;
            });
            if (same == found.end()) {
                if (!m_names.contains(player.id)) {
                    m_names.insert(player.id, nameOf(player.id));
                }
                found.append({player.id, m_names.value(player.id), state});
            } else if (state == core::PlaybackState::Playing) {
                same->state = state;
            }
        }
        return found;
    }

    [[nodiscard]] QString followedPlayer() const {
        return m_selector.applicationOf(m_followed);
    }

private:
    // One session, which is one player as Windows sees it. All of them are
    // listened to, so that which one to follow is known without asking, and
    // what the one followed has said is there when it is turned to.
    struct Player {
        // Its name among the players: the id of its application, or that and
        // a number for a second session of the same one.
        QString key;
        QString id;
        quint64 serial = 0;
        GlobalSystemMediaTransportControlsSession session{nullptr};

        winrt::event_token mediaPropertiesToken{};
        winrt::event_token playbackInfoToken{};
        winrt::event_token timelineToken{};

        // The last of each it said, and whether it said so since it was
        // listened to.
        std::optional<Playback> playback;
        std::optional<Timeline> timeline;
        bool toldPlayback = false;
        bool toldTimeline = false;
    };

    // Everything below this point runs on the thread that owns the source.

    void adoptManager(const GlobalSystemMediaTransportControlsSessionManager& manager) {
        if (!m_running) {
            return;
        }

        m_manager = manager;

        const auto bridge = m_bridge;
        m_currentSessionToken = m_manager.CurrentSessionChanged(
            [bridge, this](auto&&, auto&&) { bridge->post([this] { readSessions(); }); });
        m_sessionsToken = m_manager.SessionsChanged(
            [bridge, this](auto&&, auto&&) { bridge->post([this] { readSessions(); }); });

        readSessions();

        if (m_followed.isEmpty()) {
            // Nobody to follow at all: say so rather than nothing.
            publishNobody();
        }
    }

    // Which players there are, and which of them Windows holds to be the
    // current one. Asked again whenever either changes.
    void readSessions() {
        if (!m_running) {
            return;
        }

        std::vector<GlobalSystemMediaTransportControlsSession> sessions;
        QString current;
        try {
            for (const auto& session : m_manager.GetSessions()) {
                if (session) {
                    sessions.push_back(session);
                }
            }
            if (const auto session = m_manager.GetCurrentSession()) {
                current = toQString(session.SourceAppUserModelId());
            }
        } catch (const winrt::hresult_error& error) {
            qCWarning(logMediaSource) << "could not read the media sessions:"
                                      << toQString(error.message());
            return;
        }

        // The new ones before the gone ones, so that a player that opened its
        // session again is not left for another in between.
        std::vector<quint64> there;
        for (const auto& session : sessions) {
            const auto known =
                std::find_if(m_players.begin(), m_players.end(), [&session](const Player& player) {
                    return player.session == session;
                });
            there.push_back(known != m_players.end() ? known->serial : listenTo(session));
        }
        for (auto player = m_players.begin(); player != m_players.end();) {
            if (std::find(there.begin(), there.end(), player->serial) != there.end()) {
                ++player;
                continue;
            }
            unlisten(*player);
            const QString key = player->key;
            player = m_players.erase(player);
            m_selector.removePlayer(key);
        }

        m_selector.setSystemChoice(current);
        follow();
        emit m_owner.playersChanged();
    }

    // Returns the serial it has from now on, or 0 when it could not be
    // listened to: it was already leaving.
    quint64 listenTo(const GlobalSystemMediaTransportControlsSession& session) {
        Player player;
        player.session = session;
        player.serial = ++m_playerSerial;

        // What the new session already knows, instead of waiting for its first
        // change notification. Before it is listened to: from then on it is
        // read only as it speaks.
        player.playback = playbackOf(session);
        player.timeline = timelineOf(session);

        const quint64 serial = player.serial;
        const auto bridge = m_bridge;
        try {
            player.id = toQString(session.SourceAppUserModelId());
            player.mediaPropertiesToken =
                session.MediaPropertiesChanged([bridge, serial, this](auto&&, auto&&) {
                    bridge->post([this, serial] {
                        const Player* from = playerWith(serial);
                        if (from != nullptr && from->key == m_followed) {
                            readMediaProperties();
                        }
                    });
                });
            player.playbackInfoToken = session.PlaybackInfoChanged(
                [bridge, serial, this](const GlobalSystemMediaTransportControlsSession& from, auto&&) {
                    if (const auto told = playbackOf(from)) {
                        bridge->post([this, serial, told] {
                            if (Player* player = playerWith(serial)) {
                                player->toldPlayback = true;
                                hearPlayback(*player, *told);
                            }
                        });
                    }
                });
            player.timelineToken = session.TimelinePropertiesChanged(
                [bridge, serial, this](const GlobalSystemMediaTransportControlsSession& from, auto&&) {
                    if (const auto told = timelineOf(from)) {
                        bridge->post([this, serial, told] {
                            if (Player* player = playerWith(serial)) {
                                player->toldTimeline = true;
                                hearTimeline(*player, *told);
                            }
                        });
                    }
                });
        } catch (const winrt::hresult_error&) {
            unlisten(player);
            return 0;
        }

        player.key = m_selector.hasPlayer(player.id)
                         ? QStringLiteral("%1#%2").arg(player.id).arg(serial)
                         : player.id;
        m_players.push_back(player);
        qCInfo(logMediaSource) << "player appeared:" << player.key;

        // A state it is only passing through is all there is to go by here.
        m_selector.addPlayer(player.key, player.id);
        if (player.playback) {
            m_selector.setPlayerState(player.key, player.playback->state, m_clock.nowMs());
        }

        // Something said between the reading and the listening would be missed.
        // A session that has been quiet since can be asked again.
        QTimer::singleShot(kQuietMs, &m_owner, [this, serial] {
            Player* quiet = playerWith(serial);
            if (quiet == nullptr) {
                return;
            }
            if (!quiet->toldPlayback) {
                if (const auto told = playbackOf(quiet->session)) {
                    hearPlayback(*quiet, *told);
                }
            }
            // Hearing it may have changed which one is followed, not which
            // ones there are.
            if (!quiet->toldTimeline) {
                if (const auto told = timelineOf(quiet->session)) {
                    hearTimeline(*quiet, *told);
                }
            }
        });
        return serial;
    }

    void unlisten(const Player& player) {
        try {
            if (player.mediaPropertiesToken) {
                player.session.MediaPropertiesChanged(player.mediaPropertiesToken);
            }
            if (player.playbackInfoToken) {
                player.session.PlaybackInfoChanged(player.playbackInfoToken);
            }
            if (player.timelineToken) {
                player.session.TimelinePropertiesChanged(player.timelineToken);
            }
        } catch (const winrt::hresult_error&) {
            // Gone already, and its handlers with it.
        }
    }

    [[nodiscard]] Player* playerWith(quint64 serial) {
        const auto player = std::find_if(m_players.begin(), m_players.end(), [serial](const Player& each) {
            return each.serial == serial;
        });
        return player == m_players.end() ? nullptr : &*player;
    }

    [[nodiscard]] Player* followed() {
        const auto player = std::find_if(m_players.begin(), m_players.end(), [this](const Player& each) {
            return each.key == m_followed;
        });
        return m_followed.isEmpty() || player == m_players.end() ? nullptr : &*player;
    }

    void hearPlayback(Player& player, const Playback& playback) {
        player.playback = playback;

        const core::PlaybackState before = m_selector.playerState(player.key);
        if (!playback.changing) {
            m_selector.setPlayerState(player.key, playback.state, m_clock.nowMs());
        }

        // Turning to it says all it has said, this with it.
        if (!follow() && player.key == m_followed) {
            applyPlaybackState(playback.state);
        }
        if (m_selector.playerState(player.key) != before) {
            emit m_owner.playersChanged();
        }
    }

    void hearTimeline(Player& player, const Timeline& timeline) {
        player.timeline = timeline;
        if (player.key == m_followed) {
            applyTimeline(timeline);
        }
    }

    // Turns to the player the rules pick, if that is another one, or another
    // session of the same one. Says whether it was.
    bool follow() {
        const QString chosen = m_selector.selectedPlayer();
        const auto player = std::find_if(m_players.begin(), m_players.end(), [&chosen](const Player& each) {
            return each.key == chosen;
        });
        const quint64 serial = chosen.isEmpty() || player == m_players.end() ? 0 : player->serial;
        if (serial == m_followedSerial) {
            return false;
        }

        m_followedSerial = serial;
        m_followed = serial == 0 ? QString{} : chosen;
        // Anything the last one is still being read for is dropped.
        ++m_readSerial;
        qCInfo(logMediaSource) << "following:" << (serial == 0 ? QStringLiteral("(none)") : chosen);

        if (serial == 0) {
            publishNobody();
        } else {
            publishFollowed(*player);
        }
        emit m_owner.playersChanged();
        return true;
    }

    // No player is there to follow. Report it as an empty track rather than
    // leaving stale lyrics on screen.
    void publishNobody() {
        m_partialTrack = core::TrackInfo{};
        m_heardFrom.clear();
        m_lengthWait.stop();
        m_debouncer.submit(m_partialTrack);
        m_state = core::PlaybackState::Stopped;
        emit m_owner.playbackStateChanged(m_state);
    }

    void publishFollowed(const Player& player) {
        // Nothing this player says is about the song of the one before it.
        m_heardFrom = player.id;
        heard().song.comeBack();
        m_lengthWait.stop();

        readMediaProperties();
        if (player.playback) {
            applyPlaybackState(player.playback->state);
        }
        if (player.timeline) {
            applyTimeline(*player.timeline);
        }
    }

    // The only genuinely slow call in this file, so it is the only one that is
    // started asynchronously. Its completion arrives on a pool thread and
    // hands plain values back through the bridge.
    void readMediaProperties() {
        const Player* player = followed();
        if (player == nullptr) {
            return;
        }

        QString sourceApp;
        IAsyncOperation<GlobalSystemMediaTransportControlsSessionMediaProperties> operation{
            nullptr};
        try {
            sourceApp = player->id;
            operation = player->session.TryGetMediaPropertiesAsync();
        } catch (const winrt::hresult_error&) {
            return;
        }
        if (!operation) {
            return;
        }

        // Reads can overlap when the player announces a change twice in a
        // row, and the pictures finish in any order: only the latest read's
        // picture is shown, or the last song's cover can come back over the
        // new one's.
        const quint64 serial = ++m_readSerial;

        const auto bridge = m_bridge;
        operation.Completed(
            [bridge, sourceApp, serial, this](
                const IAsyncOperation<GlobalSystemMediaTransportControlsSessionMediaProperties>&
                    completed,
                AsyncStatus status) {
                if (status != AsyncStatus::Completed) {
                    return;
                }

                core::TrackInfo track;
                track.sourceApp = sourceApp;
                try {
                    const auto properties = completed.GetResults();
                    if (!properties) {
                        return;
                    }
                    track.title = toQString(properties.Title());
                    track.artist = toQString(properties.Artist());
                    track.album = toQString(properties.AlbumTitle());
                    if (track.artist.isEmpty()) {
                        track.artist = toQString(properties.AlbumArtist());
                    }
                } catch (const winrt::hresult_error&) {
                    return;
                }

                bridge->post([this, serial, track] {
                    if (serial == m_readSerial) {
                        applyMetadata(track);
                    }
                });

                try {
                    readThumbnail(bridge, completed.GetResults().Thumbnail(), serial);
                } catch (const winrt::hresult_error&) {
                    postArtwork(bridge, serial, {});
                }
            });
    }

    // The album art, in three steps because that is how many the Windows
    // Runtime takes: ask for the stream, read it into a buffer, copy the
    // buffer out. Every one of them can fail, and every failure means the
    // same thing to the application: there is no art for this track.
    //
    // Called on a thread of Windows' own, when this object may be gone: the
    // bridge is handed over, and nothing here is touched but through it.
    void readThumbnail(const std::shared_ptr<Bridge>& bridge,
                       const IRandomAccessStreamReference& reference,
                       quint64 serial) {
        if (!reference) {
            postArtwork(bridge, serial, {});
            return;
        }

        IAsyncOperation<IRandomAccessStreamWithContentType> opening{nullptr};
        try {
            opening = reference.OpenReadAsync();
        } catch (const winrt::hresult_error&) {
            postArtwork(bridge, serial, {});
            return;
        }

        opening.Completed([bridge,
                           serial,
                           this](const IAsyncOperation<IRandomAccessStreamWithContentType>& opened,
                                 AsyncStatus status) {
            if (status != AsyncStatus::Completed) {
                postArtwork(bridge, serial, {});
                return;
            }

            IRandomAccessStreamWithContentType stream{nullptr};
            uint32_t size = 0;
            IAsyncOperationWithProgress<IBuffer, uint32_t> reading{nullptr};
            try {
                stream = opened.GetResults();
                if (!stream) {
                    postArtwork(bridge, serial, {});
                    return;
                }
                size = static_cast<uint32_t>(std::min<uint64_t>(stream.Size(), kMaxArtworkBytes));
                if (size == 0) {
                    postArtwork(bridge, serial, {});
                    return;
                }

                reading = stream.ReadAsync(Buffer(size), size, InputStreamOptions::None);
            } catch (const winrt::hresult_error&) {
                postArtwork(bridge, serial, {});
                return;
            }

            reading.Completed(
                [bridge, serial, this, stream](const IAsyncOperationWithProgress<IBuffer, uint32_t>& read,
                                       AsyncStatus readStatus) {
                    QByteArray artwork;

                    if (readStatus == AsyncStatus::Completed) {
                        try {
                            const IBuffer buffer = read.GetResults();
                            std::vector<uint8_t> raw(buffer ? buffer.Length() : 0);
                            if (!raw.empty()) {
                                DataReader::FromBuffer(buffer).ReadBytes(raw);
                                artwork = QByteArray(reinterpret_cast<const char*>(raw.data()),
                                                     static_cast<qsizetype>(raw.size()));
                            }
                        } catch (const winrt::hresult_error&) {
                            artwork.clear();
                        }
                    }

                    postArtwork(bridge, serial, artwork);
                });
        });
    }

    void applyPlaybackState(core::PlaybackState state) {
        if (state == m_state) {
            return;
        }
        m_state = state;
        emit m_owner.playbackStateChanged(state);
    }

    void applyTimeline(const Timeline& timeline) {
        // The number has been on its way here for a moment as well.
        const qint64 ageMs =
            timeline.ageMs + std::max<qint64>(0, toMs(std::chrono::steady_clock::now() - timeline.readAt));

        const qint64 nowMs = m_clock.nowMs();
        const qint64 sampledAtMs = nowMs - ageMs;
        core::HeardSong& song = heard().song;
        song.hearTimeline(timeline.positionMs, sampledAtMs, timeline.durationMs, nowMs);

        // The duration belongs to the track, but Windows reports it on the
        // timeline, so it is merged in here and settled by the debouncer
        // together with the metadata. It is kept even before this player has
        // named its song: the name takes longer to read, and a browser says
        // the length once and not again.
        const qint64 knownMs = m_partialTrack.durationMs;
        const qint64 changeMs = qAbs(song.durationMs() - knownMs);
        if (song.isNamed() && changeMs > 0) {
            if (knownMs == 0) {
                submitTrack();
            } else if (changeMs >= kSameLengthMs && !m_lengthWait.isActive()) {
                m_lengthWait.start();
            }
        }

        emit m_owner.positionUpdated(timeline.positionMs, sampledAtMs);
    }

    // The song as it is known by now, for the debouncer to settle.
    void submitTrack() {
        m_lengthWait.stop();
        m_partialTrack.durationMs = heard().song.durationMs();
        if (heard().song.isNamed() && !m_partialTrack.isEmpty()) {
            m_debouncer.submit(m_partialTrack);
        }
    }

    // Hands a picture back to the application, unless a later read has
    // started since this one did.
    void postArtwork(const std::shared_ptr<Bridge>& bridge, quint64 serial, const QByteArray& artwork) {
        bridge->post([this, serial, artwork] {
            if (serial == m_readSerial) {
                emit m_owner.artworkChanged(artwork);
            }
        });
    }

    void applyMetadata(const core::TrackInfo& metadata) {
        // Some players name the new song before they have its picture, and
        // say nothing more when the picture comes: Spotify hands over the
        // last song's cover for a moment. So on a new song the properties
        // are read twice more, a little later, to pick the right one up.
        Heard& from = heard();
        const bool another = metadata.title != from.title || metadata.artist != from.artist;
        from.title = metadata.title;
        from.artist = metadata.artist;
        if (another) {
            for (const int laterMs : {1500, 4000}) {
                QTimer::singleShot(laterMs, &m_owner, [this] { readMediaProperties(); });
            }
        }
        const bool first = !from.song.isNamed();
        from.song.hearName(another, m_clock.nowMs());

        m_partialTrack.title = metadata.title;
        m_partialTrack.artist = metadata.artist;
        m_partialTrack.album = metadata.album;
        m_partialTrack.sourceApp = metadata.sourceApp;

        // Said again of the same song, the name says nothing of its length.
        if (another || first) {
            m_lengthWait.stop();
            m_partialTrack.durationMs = from.song.durationMs();
        }
        m_debouncer.submit(m_partialTrack);
    }

    WindowsMediaSource& m_owner;
    const core::IClock& m_clock;
    core::TrackDebouncer m_debouncer;
    std::shared_ptr<Bridge> m_bridge;

    bool m_running = false;

    // Which start is the latest.
    quint64 m_startSerial = 0;

    // Which read of the media properties is the latest; touched only on the
    // application's thread.
    quint64 m_readSerial = 0;

    // Every player there is, and the name and the serial of the one followed.
    std::vector<Player> m_players;
    quint64 m_playerSerial = 0;
    QString m_followed;
    quint64 m_followedSerial = 0;
    PlayerSelector m_selector;

    // What each application is called, asked of the desktop once.
    mutable QHash<QString, QString> m_names;

    core::PlaybackState m_state = core::PlaybackState::Stopped;

    // Metadata and duration arrive from two different Windows notifications,
    // so the track is assembled here and published once it settles.
    core::TrackInfo m_partialTrack;

    // What each application has said of the song it is on and what it called it,
    // which of them is the one followed, and the wait before a length said
    // without a name is taken for that song's.
    struct Heard {
        core::HeardSong song;
        QString title;
        QString artist;
    };
    [[nodiscard]] Heard& heard() {
        return m_heard[m_heardFrom];
    }
    QHash<QString, Heard> m_heard;
    QString m_heardFrom;
    QTimer m_lengthWait;

    GlobalSystemMediaTransportControlsSessionManager m_manager{nullptr};
    winrt::event_token m_currentSessionToken{};
    winrt::event_token m_sessionsToken{};
};

WindowsMediaSource::WindowsMediaSource(const core::IClock& clock, QObject* parent)
    : core::IMediaSource(parent), m_impl(std::make_unique<Impl>(*this, clock)) {}

WindowsMediaSource::~WindowsMediaSource() = default;

void WindowsMediaSource::start() {
    m_impl->start();
}

void WindowsMediaSource::stop() {
    m_impl->stop();
}

bool WindowsMediaSource::isRunning() const {
    return m_impl->isRunning();
}

QList<core::MediaPlayer> WindowsMediaSource::players() const {
    return m_impl->players();
}

QString WindowsMediaSource::followedPlayer() const {
    return m_impl->followedPlayer();
}

void WindowsMediaSource::setIgnoredPlayers(const QStringList& ids) {
    m_impl->setIgnoredPlayers(ids);
}

void WindowsMediaSource::setPreferredPlayer(const QString& id) {
    m_impl->setPreferredPlayer(id);
}

}  // namespace lw::platform
