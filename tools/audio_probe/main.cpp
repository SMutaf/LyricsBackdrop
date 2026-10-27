#include "audio/audio_rhythm_source.h"
#include "audio/simulated_rhythm_source.h"
#include "core/i_rhythm_source.h"
#include "platform/i_audio_capture.h"

#include <QCommandLineParser>
#include <QCoreApplication>
#include <QList>
#include <QString>
#include <QTextStream>
#include <QTimer>

#include <memory>

namespace {

// A row of bars, because a list of numbers says nothing about whether the
// analysis is following the music and a row of bars says it at a glance.
[[nodiscard]] QString bars(const QList<qreal>& levels, int height = 8) {
    static const QString blocks = QStringLiteral(" .:-=+*#@");

    QString drawn;
    drawn.reserve(levels.size());

    for (const qreal level : levels) {
        const int step = qBound(0, static_cast<int>(level * height), blocks.size() - 1);
        drawn.append(blocks.at(step));
    }

    return drawn;
}

[[nodiscard]] QString level(qreal value) {
    return QStringLiteral("%1").arg(value, 4, 'f', 2);
}

}  // namespace

// Listens to what this machine is playing and prints what it hears.
//
// This is how the capture and the analysis are checked against real music
// rather than against a synthetic signal: play something, watch the bars
// move with it and the tempo settle on what the song actually is.
int main(int argc, char* argv[]) {
    QCoreApplication application(argc, argv);
    QCoreApplication::setApplicationName(QStringLiteral("audio-probe"));
    QCoreApplication::setApplicationVersion(QStringLiteral(LW_VERSION));

    QCommandLineParser parser;
    parser.setApplicationDescription(
        QStringLiteral("Prints what the machine is playing, as the analysis hears it."));
    parser.addHelpOption();
    parser.addVersionOption();

    const QCommandLineOption binsOption(QStringLiteral("bins"),
                                        QStringLiteral("How many frequency bands to print."),
                                        QStringLiteral("count"),
                                        QStringLiteral("48"));
    const QCommandLineOption pretendOption(
        QStringLiteral("pretend"),
        QStringLiteral("Use the invented beat the editor's preview uses, and listen to nothing."));
    const QCommandLineOption secondsOption(QStringLiteral("seconds"),
                                           QStringLiteral("Stop after this long."),
                                           QStringLiteral("seconds"),
                                           QStringLiteral("0"));

    parser.addOption(binsOption);
    parser.addOption(pretendOption);
    parser.addOption(secondsOption);
    parser.process(application);

    QTextStream out(stdout);

    const int binCount = qBound(1, parser.value(binsOption).toInt(), 128);
    const int seconds = parser.value(secondsOption).toInt();

    std::unique_ptr<lw::platform::IAudioCapture> capture;
    std::unique_ptr<lw::core::IRhythmSource> rhythm;

    if (parser.isSet(pretendOption)) {
        auto invented = std::make_unique<lw::audio::SimulatedRhythmSource>();
        invented->setBinCount(binCount);
        invented->setRunning(true);

        out << "pretending, at " << invented->bpm() << " beats a minute\n";
        out.flush();

        rhythm = std::move(invented);
    } else {
        auto listening = std::make_unique<lw::audio::AudioRhythmSource>();

        lw::audio::AnalysisSettings settings;
        settings.binCount = binCount;
        listening->setSettings(settings);

        capture = lw::platform::createAudioCapture();
        if (!capture) {
            out << "this platform has nothing to listen with\n";
            return 1;
        }

        QObject::connect(capture.get(),
                         &lw::platform::IAudioCapture::samplesReady,
                         listening.get(),
                         &lw::audio::AudioRhythmSource::takeSamples);

        QObject::connect(capture.get(),
                         &lw::platform::IAudioCapture::deviceChanged,
                         [&out](const QString& name) {
                             out << "device: " << name << "\n";
                             out.flush();
                         });

        if (!capture->start()) {
            out << "could not listen: " << capture->describe() << "\n";
            return 1;
        }

        out << "listening. Play something.\n";
        out.flush();

        // What the capture made of this machine, once it has had a moment
        // to find out.
        QTimer::singleShot(1200, [&out, &capture] {
            out << "capture: " << capture->describe()
                << (capture->isCapturing() ? " [running]" : " [not running]") << "\n";
            out.flush();
        });

        rhythm = std::move(listening);
    }

    QObject::connect(rhythm.get(), &lw::core::IRhythmSource::beat, [&out](qreal strength) {
        out << "beat " << level(strength) << "\n";
        out.flush();
    });

    // Printed on a timer rather than on every frame: the analysis answers
    // ninety times a second and nobody can read that.
    QTimer printer;
    printer.setInterval(100);
    QObject::connect(&printer, &QTimer::timeout, [&] {
        const lw::core::RhythmFrame frame = rhythm->frame();

        out << (rhythm->isActive() ? "* " : "  ") << "bass " << level(frame.bass) << "  mid "
            << level(frame.mid) << "  treble " << level(frame.treble) << "  beat "
            << level(frame.beatStrength) << "  bpm " << QString::number(frame.tempoBpm, 'f', 1)
            << "  phase " << level(frame.tempoPhase) << "  |" << bars(frame.bins) << "|\n";
        out.flush();
    });
    printer.start();

    if (seconds > 0) {
        QTimer::singleShot(seconds * 1000, &application, [&] {
            if (capture) {
                capture->stop();
            }
            QCoreApplication::quit();
        });
    }

    return QCoreApplication::exec();
}
