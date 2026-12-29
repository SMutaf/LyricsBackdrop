#pragma once

#include <QString>

#include <memory>

namespace lw::platform {

// What the application is started with at login, to come up without its window.
inline constexpr char kBackgroundOption[] = "background";

// Starting with the user's session.
//
// Never on by default: an application that puts itself into a login without
// being asked is one the user has to go and find out how to remove. The first
// run asks instead.
class IAutostart {
public:
    IAutostart() = default;
    virtual ~IAutostart() = default;

    IAutostart(const IAutostart&) = delete;
    IAutostart& operator=(const IAutostart&) = delete;
    IAutostart(IAutostart&&) = delete;
    IAutostart& operator=(IAutostart&&) = delete;

    [[nodiscard]] virtual bool isEnabled() const = 0;

    // Returns whether the change took effect, so the settings window can show
    // what is true rather than what was asked for.
    virtual bool setEnabled(bool enabled) = 0;

    // Where the entry lives, for the settings window and for anyone trying to
    // work out why it did not take.
    [[nodiscard]] virtual QString describe() const = 0;
};

// Creates the adapter for the platform this build targets.
[[nodiscard]] std::unique_ptr<IAutostart> createAutostart();

// The same adapter pointed somewhere else: a registry key on Windows, a
// directory on Linux.
//
// This exists for the tests. The real entry belongs to whoever is using the
// machine, and a test that writes to it leaves their login pointing at a test
// binary, which is exactly as bad as it sounds.
[[nodiscard]] std::unique_ptr<IAutostart> createAutostartIn(const QString& location);

}  // namespace lw::platform
