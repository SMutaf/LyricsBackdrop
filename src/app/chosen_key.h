#pragma once

#include <QObject>
#include <QString>

#include <memory>

namespace lw::platform {
class IGlobalHotkey;
}  // namespace lw::platform

namespace lw::app {

// A key the user has chosen for something, heard from whatever window they
// are in: which one it is, whether it can be had, and letting go of it while
// another is being chosen.
class ChosenKey : public QObject {
    Q_OBJECT

public:
    // The listener may be nothing, where an application cannot hear a key
    // pressed in another one.
    explicit ChosenKey(std::unique_ptr<platform::IGlobalHotkey> listener, QObject* parent = nullptr);
    ~ChosenKey() override;

    // Whether a key can be heard from other windows at all here.
    [[nodiscard]] bool canBeHeard() const;

    // Whether the one chosen is really being heard. False when another
    // application has it.
    [[nodiscard]] bool works() const;

    // The key to listen for, by its portable name, or none.
    void follow(const QString& name);

    // While a new key is being chosen the old one is let go, so that pressing
    // it is a choice like any other.
    [[nodiscard]] bool isChoosing() const;
    void setChoosing(bool choosing);

    // The name of a key as the settings keep it, for a key just pressed, or
    // nothing for one that cannot be used: a letter alone would be taken from
    // everything the user types.
    [[nodiscard]] static QString nameOf(int key, int modifiers);

signals:
    void pressed();

    // Another key, or the same one gained or lost.
    void worksChanged();
    void choosingChanged();

private:
    void listen(bool another);

    std::unique_ptr<platform::IGlobalHotkey> m_listener;
    QString m_name;
    bool m_works = false;
    bool m_choosing = false;
};

}  // namespace lw::app
