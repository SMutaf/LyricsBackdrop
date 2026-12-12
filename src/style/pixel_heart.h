#pragma once

#include "core/i_rhythm_source.h"

#include <QList>
#include <QtGlobal>

#include <cstdint>
#include <vector>

namespace lw::style {

// How a pixel heart behaves.
struct PixelHeartSettings {
    // How many pixels across the heart is. Few is chunky and old; many is
    // finer and closer to a drawing.
    int cells = 19;

    // How much the beat throws the heart's own pixels about, and how many
    // sparks fly off it, each as a share of a lot.
    qreal kick = 0.6;
    qreal sparks = 0.6;

    // Whether the heart fills from the point up with how loud the song is
    // just now, beside how loud it has been: an empty outline in a quiet
    // verse, full to the top in the chorus.
    bool fill = false;

    [[nodiscard]] bool isUsable() const;
};

// A heart drawn in pixels that beats with the music and throws pixels off.
//
// The heart is a bitmap: a few hundred square pixels on a grid, each of
// one of four shades -- an outline, the body, the shadow at the lower
// right and a highlight on the upper left lobe -- which is all pixel art
// ever has. Every one of them is also a small body on a spring tied to its
// own place on the grid, so a beat can throw them out and they come back
// on their own: the heart is pushed about but always there.
//
// What flies off it are sparks: pixels let go of an edge of the heart on
// a beat, which leave their place empty for a moment and drift up and
// out, shrinking and fading. The place grows back. A drop throws a great
// many at once.
//
// With the music stopped the heart is not still: it beats on its own,
// slowly and softly, the two beats of a heart a little over once a second.
//
// Nothing is drawn here. What is handed over is a list of squares --
// where, how big, which shade, how much there -- in pixels of the heart,
// from its middle; the view decides how big a pixel of the heart is on
// the screen.
class PixelHeart {
public:
    static constexpr int kFewestCells = 9;
    static constexpr int kMostCells = 41;

    // The most sparks in the air at once.
    static constexpr int kMostSparks = 700;

    // How many numbers describe one square in the list handed over: across
    // and down from the heart's middle, and its side, in the heart's own
    // pixels; its shade, nought to three; and how much of it is there.
    static constexpr int kNumbersPerSquare = 5;

    // The shades.
    static constexpr int kOutline = 0;
    static constexpr int kBody = 1;
    static constexpr int kShadow = 2;
    static constexpr int kHighlight = 3;

    PixelHeart();

    void configure(const PixelHeartSettings& settings);

    // Moved on by however long has passed, hearing what is playing.
    void advance(const core::RhythmFrame& frame, bool active, int elapsedMs);

    // How many pixels across and down the heart's grid is.
    [[nodiscard]] int across() const;
    [[nodiscard]] int down() const;

    // How many pixels make the heart, and how many sparks are flying.
    [[nodiscard]] int pixelCount() const;
    [[nodiscard]] int sparkCount() const;

    // How far the heart's own pixels are from home, the furthest of them,
    // in pixels of the heart.
    [[nodiscard]] qreal furthestOut() const;

    // How much bigger than itself the heart is just now: a beat swells it.
    // The squares handed over are at the heart's own size; whoever draws
    // them grows its pixels by this, in whole screen pixels, so every
    // pixel of the heart stays as big as every other.
    [[nodiscard]] qreal swell() const;

    // How bright the outline flashes, nought to one: at once on a kick and
    // gone within a quarter of a second.
    [[nodiscard]] qreal flash() const;

    // How full the heart is, nought to one, when it fills with the music.
    [[nodiscard]] qreal fullness() const;

    // Everything to draw, heart first and sparks over it.
    [[nodiscard]] QList<qreal> squares() const;

    [[nodiscard]] bool isAtRest() const;

private:
    struct Pixel {
        qreal homeX = 0.0;
        qreal homeY = 0.0;
        qreal x = 0.0;
        qreal y = 0.0;
        qreal vx = 0.0;
        qreal vy = 0.0;
        int shade = kBody;
        bool edge = false;

        // Seconds until a pixel that flew off is back, and how far back.
        qreal away = 0.0;
    };

    struct Spark {
        qreal x = 0.0;
        qreal y = 0.0;
        qreal vx = 0.0;
        qreal vy = 0.0;
        qreal age = 0.0;
        qreal life = 1.0;
        int shade = kBody;

        // A glint: half a pixel from the start, and gone quickly.
        bool small = false;
    };

    void build();
    void strike(qreal strength, bool dropped);
    void step(qreal seconds);
    void launch(int count, qreal speed, bool takesThePixel = true);
    void shake(qreal strength);
    void glint(qreal strength);
    [[nodiscard]] qreal random();

    PixelHeartSettings m_settings;
    int m_across = 0;
    int m_down = 0;
    std::vector<Pixel> m_pixels;
    std::vector<Spark> m_sparks;

    qreal m_swell = 0.0;
    qreal m_swellSpeed = 0.0;
    qreal m_pulse = 0.0;
    qreal m_presence = 0.0;
    qreal m_intensity = 0.0;
    qreal m_lastBeat = 0.0;
    qreal m_lastKick = 0.0;
    qreal m_lastSnare = 0.0;
    qreal m_lastHat = 0.0;
    qreal m_drumsHeardFor = 0.0;
    qreal m_lastDrop = 0.0;
    qreal m_trickle = 0.0;
    qreal m_flash = 0.0;

    // How loud it is beside the loudest it has been lately, and that loudest.
    qreal m_fullness = 0.0;
    qreal m_loudest = 0.0;

    // The heart's top and bottom rows, in its own pixels from its middle.
    qreal m_top = 0.0;
    qreal m_bottom = 0.0;

    // Where the heart is in its own slow beat while nothing plays.
    qreal m_restingPhase = 0.0;

    std::uint32_t m_seed = 0x9e3779b9U;
};

}  // namespace lw::style
