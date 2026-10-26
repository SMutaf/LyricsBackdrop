#include "classifier/content_classifier.h"

#include "classifier/classification_rules.h"
#include "classifier/i_music_lookup.h"
#include "lyrics/title_normalizer.h"

#include <QLoggingCategory>

namespace lw::classifier {
namespace {

Q_LOGGING_CATEGORY(logClassifier, "lw.classifier")

}  // namespace

ContentClassifier::ContentClassifier(QObject* parent) : QObject(parent) {}

void ContentClassifier::setMusicLookup(IMusicLookup* lookup) {
    if (m_lookup == lookup) {
        return;
    }

    if (m_lookup != nullptr) {
        disconnect(m_lookup, nullptr, this, nullptr);
    }

    m_lookup = lookup;

    if (m_lookup != nullptr) {
        connect(
            m_lookup, &IMusicLookup::lookupFinished, this, &ContentClassifier::onLookupFinished);
        connect(m_lookup, &IMusicLookup::lookupFailed, this, &ContentClassifier::onLookupFailed);
        connect(m_lookup, &QObject::destroyed, this, [this] { m_lookup = nullptr; });
    }
}

QString ContentClassifier::answerKey(const core::TrackInfo& track) {
    // The cleaned-up names, so the same song reported differently by two
    // players is one remembered answer.
    const lyrics::NormalizedTrack normalized = lyrics::normalize(track);
    return normalized.artist.toCaseFolded() + QLatin1Char('\n') + normalized.title.toCaseFolded();
}

void ContentClassifier::classify(quint64 requestId, const core::TrackInfo& track) {
    cancel(requestId);

    const ContentClass fromRules = classifyByRules(track);
    if (fromRules != ContentClass::Uncertain) {
        emit classified(requestId, fromRules);
        return;
    }

    const QString key = answerKey(track);
    const auto remembered = m_answers.constFind(key);
    if (remembered != m_answers.constEnd()) {
        emit classified(requestId, remembered.value());
        return;
    }

    if (m_lookup == nullptr) {
        emit classified(requestId, ContentClass::Uncertain);
        return;
    }

    const lyrics::NormalizedTrack normalized = lyrics::normalize(track);
    m_inFlight.emplace(requestId, key);

    qCDebug(logClassifier) << "asking the database about" << normalized.artist << normalized.title;
    m_lookup->lookup(requestId, normalized.artist, normalized.title);
}

void ContentClassifier::cancel(quint64 requestId) {
    if (m_inFlight.erase(requestId) == 0) {
        return;
    }

    if (m_lookup != nullptr) {
        m_lookup->cancel(requestId);
    }
}

void ContentClassifier::onLookupFinished(quint64 requestId, bool recordingExists) {
    const auto inFlight = m_inFlight.find(requestId);
    if (inFlight == m_inFlight.end()) {
        return;
    }

    const QString key = inFlight->second;
    m_inFlight.erase(inFlight);

    const ContentClass result = recordingExists ? ContentClass::Music : ContentClass::NotMusic;
    remember(key, result);

    emit classified(requestId, result);
}

void ContentClassifier::onLookupFailed(quint64 requestId) {
    if (m_inFlight.erase(requestId) == 0) {
        return;
    }

    // Nothing was learned, so nothing is remembered: the next play of this
    // track asks again rather than inheriting a verdict from an outage.
    emit classified(requestId, ContentClass::Uncertain);
}

void ContentClassifier::remember(const QString& key, ContentClass result) {
    if (m_answers.size() >= kMaxRememberedAnswers) {
        m_answers.clear();
    }
    m_answers.insert(key, result);
}

int ContentClassifier::rememberedAnswerCount() const {
    return static_cast<int>(m_answers.size());
}

void ContentClassifier::forgetAnswers() {
    m_answers.clear();
}

}  // namespace lw::classifier
