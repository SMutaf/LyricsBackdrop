#pragma once

#include <QKeySequence>
#include <QObject>

#include <memory>

namespace lw::platform {

// One key that is heard whatever window the user is in.
//
// Taken from every other application while it is held, so it is held only
// while there is a use for it and let go as soon as there is not.
class IGlobalHotkey : public QObject {
    Q_OBJECT

public:
    using QObject::QObject;
    ~IGlobalHotkey() override = default;

    // Listens for this key instead of the one before. An empty one listens
    // for nothing. False when the key cannot be had: another application has
    // it, or it is not one that can be listened for.
    [[nodiscard]] virtual bool setKey(const QKeySequence& key) = 0;

signals:
    void pressed();
};

// The listener for this platform, or nothing where an application may not
// hear a key pressed in another one.
[[nodiscard]] std::unique_ptr<IGlobalHotkey> createGlobalHotkey();

// Keeps the display from being dimmed or put out for want of a key being
// pressed, as a film does. Asked for on the thread the application runs on.
void keepDisplayAwake(bool awake);

}  // namespace lw::platform
