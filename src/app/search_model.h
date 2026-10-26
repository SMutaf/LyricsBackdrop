#pragma once

#include "core/lyrics_result.h"
#include "lyrics/lrclib_response.h"

#include <QAbstractListModel>
#include <QByteArray>
#include <QHash>
#include <QList>
#include <QString>
#include <QtGlobal>

namespace lw::app {

// The versions a search found, for the list the user picks from.
//
// Songs come back several times over, from different releases, and the only
// way to tell one from another is how long it runs and whether it is timed.
// So the list shows exactly that, and says which is closest to what is
// playing rather than leaving the user to subtract.
class SearchModel : public QAbstractListModel {
    Q_OBJECT

    Q_PROPERTY(int count READ rowCount NOTIFY countChanged)

public:
    enum Role {
        TitleRole = Qt::UserRole + 1,
        ArtistRole,
        AlbumRole,
        DurationRole,
        DurationDeltaRole,
        SyncedRole,
        PreviewRole,
    };
    Q_ENUM(Role)

    explicit SearchModel(QObject* parent = nullptr);

    [[nodiscard]] int rowCount(const QModelIndex& parent = {}) const override;
    [[nodiscard]] QVariant data(const QModelIndex& index, int role) const override;
    [[nodiscard]] QHash<int, QByteArray> roleNames() const override;

    // The track the user is choosing for. Only used to say how far each
    // version is from it.
    void setReferenceDurationMs(qint64 durationMs);
    [[nodiscard]] qint64 referenceDurationMs() const;

    void setCandidates(const QList<lyrics::LrclibCandidate>& candidates);
    void clear();

    // The result to store for the track, built from the row the user chose.
    // An index outside the list gives nothing found, which no caller should
    // store.
    [[nodiscard]] core::LyricsResult resultAt(int row) const;

    // How long a version runs, written the way a music player writes it.
    [[nodiscard]] static QString formatDuration(qint64 durationMs);

signals:
    void countChanged();

private:
    QList<lyrics::LrclibCandidate> m_candidates;
    qint64 m_referenceDurationMs = 0;
};

}  // namespace lw::app
