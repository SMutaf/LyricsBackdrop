#include "platform/give_back_memory.h"

#include <QObject>
#include <QTest>

#include <windows.h>

#include <psapi.h>

#include <cstddef>
#include <memory>

// What is handed back leaves the figure the task manager shows, and nothing
// that was in it is lost.
class TestGiveBackMemory : public QObject {
    Q_OBJECT

private slots:
    void letsGoOfWhatIsNotInUse();
};

namespace {

std::size_t inMemory() {
    PROCESS_MEMORY_COUNTERS counters{};
    counters.cb = sizeof(counters);
    GetProcessMemoryInfo(GetCurrentProcess(), &counters, sizeof(counters));
    return counters.WorkingSetSize;
}

}  // namespace

void TestGiveBackMemory::letsGoOfWhatIsNotInUse() {
    constexpr std::size_t kSize = std::size_t{64} * 1024 * 1024;
    constexpr std::size_t kPage = 4096;

    const auto held = std::make_unique<unsigned char[]>(kSize);
    for (std::size_t at = 0; at < kSize; at += kPage) {
        held[at] = static_cast<unsigned char>(at / kPage % 251);
    }
    const std::size_t before = inMemory();
    QVERIFY(before > kSize);

    lw::platform::giveBackUnusedMemory();
    QVERIFY(inMemory() < before - kSize / 2);

    bool same = true;
    for (std::size_t at = 0; at < kSize; at += kPage) {
        same = same && held[at] == static_cast<unsigned char>(at / kPage % 251);
    }
    QVERIFY(same);
}

QTEST_GUILESS_MAIN(TestGiveBackMemory)

#include "tst_give_back_memory.moc"
