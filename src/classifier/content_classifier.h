#pragma once

#include "classifier/content_class.h"
#include "core/track_info.h"

#include <QHash>
#include <QObject>
#include <QString>
#include <QtGlobal>

#include <map>

namespace lw::classifier {

class IMusicLookup;

// Answers whether what is playing is a song.
//
// It asks the rules first, which settle most cases for nothing: a player that
// only plays music, or metadata that clearly is or is not a track. Only what
// the rules leave Uncertain is worth asking a music database about, and the
// answer to that is remembered so the same track is never looked up twice.
//
// Without a lookup, or when one fails, the answer stays Uncertain. That is
// deliberate: callers act on Music and keep quiet otherwise, so a service
// that cannot be reached makes the application silent rather than wrong.
class ContentClassifier : public QObject {
    Q_OBJECT

public:
    // Beyond this many remembered answers the memory is emptied. They cost a
    // lookup each to recreate and nothing else, so there is no reason to
    // manage them more carefully than that.
    static constexpr int kMaxRememberedAnswers = 512;

    explicit ContentClassifier(QObject* parent = nullptr);

    // The database consulted for the Uncertain cases. Observed, not owned;
    // without one the classifier never reaches outside. It may be set to
    // nullptr to turn the lookups off.
    void setMusicLookup(IMusicLookup* lookup);

    // Classifies a track. The answer arrives through classified(), which is
    // emitted immediately when the rules alone settle it or the answer is
    // already remembered, and later when a lookup is needed.
    void classify(quint64 requestId, const core::TrackInfo& track);
    void cancel(quint64 requestId);

    [[nodiscard]] int rememberedAnswerCount() const;
    void forgetAnswers();

signals:
    void classified(quint64 requestId, lw::classifier::ContentClass result);

private:
    void onLookupFinished(quint64 requestId, bool recordingExists);
    void onLookupFailed(quint64 requestId);
    void remember(const QString& key, ContentClass result);

    [[nodiscard]] static QString answerKey(const core::TrackInfo& track);

    IMusicLookup* m_lookup = nullptr;

    // Request id to the key its answer will be remembered under.
    std::map<quint64, QString> m_inFlight;
    QHash<QString, ContentClass> m_answers;
};

}  // namespace lw::classifier
