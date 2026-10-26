#pragma once

#include <QString>
#include <QtGlobal>

namespace lw::app {

// Writing what happened to a file.
//
// An application that runs all day in the background is one whose problems
// are reported hours after they happened, by someone who was not watching a
// console. A log file is the only way that report can say anything useful.
//
// The file is rotated so that it cannot grow without limit on a machine the
// application never leaves.
class Logging {
public:
    // Small enough that a user can send one, large enough to hold a day.
    static constexpr qint64 kMaxFileBytes = 2 * 1024 * 1024;

    // The current file plus this many older ones.
    static constexpr int kKeptFiles = 3;

    // Starts writing to `path`, rotating what is there if it is already full.
    // Messages still go to the console as well, so running it from a terminal
    // works as it did.
    static bool start(const QString& path);
    static void stop();

    [[nodiscard]] static QString defaultPath();
    [[nodiscard]] static QString currentPath();

    // Rotates now. Exposed because it is the part worth testing: whether it
    // keeps the right number of files and loses none of them.
    static void rotate(const QString& path);
};

}  // namespace lw::app
