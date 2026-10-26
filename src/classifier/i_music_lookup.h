#pragma once

#include <QObject>
#include <QString>
#include <QtGlobal>

namespace lw::classifier {

// Asks an outside service whether a recording by this name exists.
//
// It is an interface so the classifier can be tested without a network, and
// so a different database could answer instead.
class IMusicLookup : public QObject {
    Q_OBJECT

public:
    explicit IMusicLookup(QObject* parent = nullptr) : QObject(parent) {}

    // The id is echoed back in the answer, so a reply for a track that is no
    // longer playing can be discarded.
    virtual void lookup(quint64 requestId, const QString& artist, const QString& title) = 0;
    virtual void cancel(quint64 requestId) = 0;

signals:
    // Whether the service knows a recording matching the request.
    void lookupFinished(quint64 requestId, bool recordingExists);

    // The service could not be reached or did not answer. Nothing was
    // learned, which is not the same as "no such recording".
    void lookupFailed(quint64 requestId);
};

}  // namespace lw::classifier
