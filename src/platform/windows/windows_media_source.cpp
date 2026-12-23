#include "platform/windows/windows_media_source.h"

#include "core/enums.h"
#include "core/i_clock.h"
#include "core/track_debouncer.h"
#include "core/track_info.h"

#include <QByteArray>
#include <QLoggingCategory>
#include <QMetaObject>
#include <QString>
#include <QTimer>
#include <QtGlobal>

#include <algorithm>
#include <chrono>
#include <mutex>
#include <optional>
#include <utility>
#include <vector>

// The WinRT headers pull in windows.h, so they come last and the preprocessor
// noise windows.h brings with it is switched off in the build configuration.
#include <unknwn.h>
#include <winrt/Windows.Foundation.h>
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

std::optional<core::PlaybackState> playbackStateOf(
    const GlobalSystemMediaTransportControlsSession& session) {
    try {
        const auto told = session ? session.GetPlaybackInfo() : nullptr;
        if (!told) {
            return std::nullopt;
        }
        return toPlaybackState(told.PlaybackStatus());
    } catch (const winrt::hresult_error&) {
        return std::nullopt;
    }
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
                if (!track.isEmpty() && m_heardAtMs >= 0 && m_heardAtMs >= m_songSinceMs) {
                    emit m_owner.positionUpdated(m_heardPositionMs, m_heardSampledAtMs);
                }
            });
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

        const auto bridge = m_bridge;
        try {
            GlobalSystemMediaTransportControlsSessionManager::RequestAsync().Completed(
                [bridge,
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
                    bridge->post([this, manager] { adoptManager(manager); });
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

        detachFromSession();

        if (m_manager && m_currentSessionToken) {
            m_manager.CurrentSessionChanged(m_currentSessionToken);
        }
        m_currentSessionToken = {};
        m_manager = nullptr;

        m_partialTrack = core::TrackInfo{};
        m_debouncer.reset();
    }

    [[nodiscard]] bool isRunning() const {
        return m_running;
    }

private:
    // Everything below this point runs on the thread that owns the source.

    void adoptManager(const GlobalSystemMediaTransportControlsSessionManager& manager) {
        if (!m_running) {
            return;
        }

        m_manager = manager;

        const auto bridge = m_bridge;
        m_currentSessionToken = m_manager.CurrentSessionChanged(
            [bridge, this](auto&&, auto&&) { bridge->post([this] { attachToCurrentSession(); }); });

        attachToCurrentSession();
    }

    void attachToCurrentSession() {
        if (!m_running) {
            return;
        }

        detachFromSession();

        GlobalSystemMediaTransportControlsSession session{nullptr};
        try {
            session = m_manager.GetCurrentSession();
        } catch (const winrt::hresult_error&) {
            session = nullptr;
        }

        if (!session) {
            // No player is registered with the system at all. Report it as an
            // empty track rather than leaving stale lyrics on screen.
            m_partialTrack = core::TrackInfo{};
            m_debouncer.submit(m_partialTrack);
            emit m_owner.playbackStateChanged(core::PlaybackState::Stopped);
            return;
        }

        m_session = session;

        // Nothing this player says is about the song of the one before it.
        m_sessionNamed = false;
        m_heardAtMs = -1;
        m_songSinceMs = m_clock.nowMs();

        // What the new session already knows, instead of waiting for its first
        // change notification. Before it is listened to: from then on it is
        // read only as it speaks.
        const std::optional<core::PlaybackState> state = playbackStateOf(m_session);
        const std::optional<Timeline> timeline = timelineOf(m_session);

        const quint64 serial = ++m_sessionSerial;
        m_toldState = false;
        m_toldTimeline = false;

        const auto bridge = m_bridge;
        m_mediaPropertiesToken = m_session.MediaPropertiesChanged(
            [bridge, this](auto&&, auto&&) { bridge->post([this] { readMediaProperties(); }); });
        m_playbackInfoToken = m_session.PlaybackInfoChanged(
            [bridge, serial, this](const GlobalSystemMediaTransportControlsSession& from, auto&&) {
                if (const auto told = playbackStateOf(from)) {
                    bridge->post([this, serial, told] {
                        if (serial == m_sessionSerial) {
                            m_toldState = true;
                            applyPlaybackState(*told);
                        }
                    });
                }
            });
        m_timelineToken = m_session.TimelinePropertiesChanged(
            [bridge, serial, this](const GlobalSystemMediaTransportControlsSession& from, auto&&) {
                if (const auto told = timelineOf(from)) {
                    bridge->post([this, serial, told] {
                        if (serial == m_sessionSerial) {
                            m_toldTimeline = true;
                            applyTimeline(*told);
                        }
                    });
                }
            });

        readMediaProperties();
        if (state) {
            applyPlaybackState(*state);
        }
        if (timeline) {
            applyTimeline(*timeline);
        }

        // Something said between the reading and the listening would be missed.
        // A session that has been quiet since can be asked again.
        QTimer::singleShot(kQuietMs, &m_owner, [this, serial] {
            if (serial != m_sessionSerial || !m_session) {
                return;
            }
            if (!m_toldState) {
                if (const auto told = playbackStateOf(m_session)) {
                    applyPlaybackState(*told);
                }
            }
            if (!m_toldTimeline) {
                if (const auto told = timelineOf(m_session)) {
                    applyTimeline(*told);
                }
            }
        });
    }

    void detachFromSession() {
        // Anything of its still on the way here is dropped.
        ++m_sessionSerial;

        if (m_session) {
            if (m_mediaPropertiesToken) {
                m_session.MediaPropertiesChanged(m_mediaPropertiesToken);
            }
            if (m_playbackInfoToken) {
                m_session.PlaybackInfoChanged(m_playbackInfoToken);
            }
            if (m_timelineToken) {
                m_session.TimelinePropertiesChanged(m_timelineToken);
            }
        }

        m_mediaPropertiesToken = {};
        m_playbackInfoToken = {};
        m_timelineToken = {};
        m_session = nullptr;
    }

    // The only genuinely slow call in this file, so it is the only one that is
    // started asynchronously. Its completion arrives on a pool thread and
    // hands plain values back through the bridge.
    void readMediaProperties() {
        if (!m_session) {
            return;
        }

        QString sourceApp;
        IAsyncOperation<GlobalSystemMediaTransportControlsSessionMediaProperties> operation{
            nullptr};
        try {
            sourceApp = toQString(m_session.SourceAppUserModelId());
            operation = m_session.TryGetMediaPropertiesAsync();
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
                    readThumbnail(completed.GetResults().Thumbnail(), serial);
                } catch (const winrt::hresult_error&) {
                    postArtwork(bridge, serial, {});
                }
            });
    }

    // The album art, in three steps because that is how many the Windows
    // Runtime takes: ask for the stream, read it into a buffer, copy the
    // buffer out. Every one of them can fail, and every failure means the
    // same thing to the application: there is no art for this track.
    void readThumbnail(const IRandomAccessStreamReference& reference, quint64 serial) {
        const auto bridge = m_bridge;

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
        const qint64 durationMs = timeline.durationMs;
        // The number has been on its way here for a moment as well.
        const qint64 ageMs =
            timeline.ageMs + std::max<qint64>(0, toMs(std::chrono::steady_clock::now() - timeline.readAt));

        // The duration belongs to the track, but Windows reports it on the
        // timeline, so it is merged in here and settled by the debouncer
        // together with the metadata. It is kept even before this player has
        // named its song: the name takes longer to read, and a browser says
        // the length once and not again.
        if (durationMs != m_partialTrack.durationMs) {
            m_partialTrack.durationMs = durationMs;
            if (m_sessionNamed && !m_partialTrack.isEmpty()) {
                m_debouncer.submit(m_partialTrack);
            }
        }

        m_heardAtMs = m_clock.nowMs();
        m_heardPositionMs = timeline.positionMs;
        m_heardSampledAtMs = m_heardAtMs - ageMs;

        emit m_owner.positionUpdated(m_heardPositionMs, m_heardSampledAtMs);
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
        if (metadata.title != m_partialTrack.title || metadata.artist != m_partialTrack.artist) {
            for (const int laterMs : {1500, 4000}) {
                QTimer::singleShot(laterMs, &m_owner, [this] { readMediaProperties(); });
            }

            // From here on a position is this song's. The first name a player
            // gives is of the song it was already telling the position of.
            if (m_sessionNamed) {
                m_songSinceMs = m_clock.nowMs();
            }
        }
        m_sessionNamed = true;

        m_partialTrack.title = metadata.title;
        m_partialTrack.artist = metadata.artist;
        m_partialTrack.album = metadata.album;
        m_partialTrack.sourceApp = metadata.sourceApp;
        m_debouncer.submit(m_partialTrack);
    }

    WindowsMediaSource& m_owner;
    const core::IClock& m_clock;
    core::TrackDebouncer m_debouncer;
    std::shared_ptr<Bridge> m_bridge;

    bool m_running = false;

    // Which read of the media properties is the latest; touched only on the
    // application's thread.
    quint64 m_readSerial = 0;

    // Which session is listened to, and whether it has spoken since.
    quint64 m_sessionSerial = 0;
    bool m_toldState = false;
    bool m_toldTimeline = false;

    core::PlaybackState m_state = core::PlaybackState::Stopped;

    // Metadata and duration arrive from two different Windows notifications,
    // so the track is assembled here and published once it settles.
    core::TrackInfo m_partialTrack;

    // Whether this player has named a song yet, and since when it is on the
    // one it is on.
    bool m_sessionNamed = false;
    qint64 m_songSinceMs = 0;

    // The last position it told, and when; -1 for none yet.
    qint64 m_heardAtMs = -1;
    qint64 m_heardPositionMs = 0;
    qint64 m_heardSampledAtMs = 0;

    GlobalSystemMediaTransportControlsSessionManager m_manager{nullptr};
    GlobalSystemMediaTransportControlsSession m_session{nullptr};
    winrt::event_token m_currentSessionToken{};
    winrt::event_token m_mediaPropertiesToken{};
    winrt::event_token m_playbackInfoToken{};
    winrt::event_token m_timelineToken{};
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

}  // namespace lw::platform
