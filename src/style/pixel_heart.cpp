#include "style/pixel_heart.h"

#include <algorithm>
#include <cmath>

namespace lw::style {

namespace {

// Anything quieter than this is nothing playing.
constexpr qreal kQuiet = 0.004;

// A beat is the moment it lands: past this, and risen this much since the
// frame before.
//
// Lower than a lighting desk's: a heart that waits for only the hardest
// beats looks like it is not listening.
constexpr qreal kBeatFrom = 0.2;
constexpr qreal kBeatRise = 0.08;

// How long the swell the music itself pushes takes to fall away. It rises
// in the frame the beat is heard -- the same way the ink's core does --
// and a spring pushed instead peaked a seventh of a second late, which is
// a heart visibly behind the music.
constexpr qreal kPulseFallsSeconds = 0.18;

// A drop is the music's own drop arriving past this from below it.
constexpr qreal kDropFrom = 0.15;

// The longest slice a spring is stepped by at once. Stepped a tenth of a
// second in one go it overshoots and flies off; in slices this thin it does
// what the equation says.
constexpr qreal kLongestStep = 1.0 / 120.0;

// How stiff the spring holding each pixel to its place is, and how much it
// is damped: a little under half of what would stop it dead, so a pixel
// thrown out comes back with one small bounce, which reads as elastic
// rather than as a pixel sliding home.
constexpr qreal kPixelStiffness = 90.0;
constexpr qreal kPixelDamping = 9.0;

// The same for the heart's swell, which is quicker: a heartbeat is a sharp
// push and a quick fall.
constexpr qreal kSwellStiffness = 170.0;
constexpr qreal kSwellDamping = 15.0;

// How much bigger a full swell makes the heart.
constexpr qreal kSwellSize = 0.14;

// How quickly the outline's flash fades, and how long the loudest the heart
// fills against is remembered.
constexpr qreal kFlashFadesSeconds = 0.09;
constexpr qreal kLoudestForgottenSeconds = 18.0;

// How much of an empty part of a filling heart is still drawn: enough to
// see the shape it will fill.
constexpr qreal kEmptyShows = 0.22;

// The most of the heart that may be away at once, as sparks, so that what
// is left is always plainly a heart.
constexpr qreal kMostAway = 0.12;

// How long a pixel that flew off stays gone before it starts to come back,
// and how long it then takes.
constexpr qreal kAwayAtLeast = 0.25;
constexpr qreal kAwayAtMost = 0.7;
constexpr qreal kRegrows = 0.15;

// Sparks float: a little lift upwards every second, and a drag that slows
// them, so they rise and hang rather than fly off the screen.
constexpr qreal kSparkLift = 3.5;
constexpr qreal kSparkDrag = 1.3;

// The heart's own slow beat while nothing plays: how long one is, and when
// in it the second, softer beat falls.
constexpr qreal kRestingBeatSeconds = 1.15;
constexpr qreal kSecondBeatAt = 0.2;

// Up at once, down over a while.
[[nodiscard]] qreal followed(qreal held, qreal heard, qreal downSeconds, qreal seconds) {
    if (heard >= held) {
        return heard;
    }
    return heard + (held - heard) * std::exp(-seconds / downSeconds);
}

[[nodiscard]] qreal towards(qreal held, qreal wanted, qreal overSeconds, qreal seconds) {
    if (overSeconds <= 0.0) {
        return wanted;
    }
    return held + (wanted - held) * (1.0 - std::exp(-seconds / overSeconds));
}

// The plainest heart there is, with y up: nought on its edge, below
// nought inside.
[[nodiscard]] qreal heartAt(qreal x, qreal y) {
    const qreal a = x * x + y * y - 1.0;
    return a * a * a - x * x * y * y * y;
}

}  // namespace

bool PixelHeartSettings::isUsable() const {
    return cells >= PixelHeart::kFewestCells && cells <= PixelHeart::kMostCells && kick >= 0.0 &&
           sparks >= 0.0;
}

PixelHeart::PixelHeart() {
    build();
}

void PixelHeart::configure(const PixelHeartSettings& settings) {
    PixelHeartSettings wanted = settings;
    wanted.cells = std::clamp(wanted.cells, kFewestCells, kMostCells);
    wanted.kick = std::clamp<qreal>(wanted.kick, 0.0, 1.0);
    wanted.sparks = std::clamp<qreal>(wanted.sparks, 0.0, 1.0);

    const bool regrid = wanted.cells != m_settings.cells || m_pixels.empty();
    m_settings = wanted;

    if (regrid) {
        build();
    }
}

void PixelHeart::build() {
    // An odd number across, so the heart has a middle column and the cleft
    // and the point fall on it.
    m_across = m_settings.cells | 1;
    m_down = std::max(3, static_cast<int>(std::lround(m_across * 0.9)));

    m_pixels.clear();
    m_sparks.clear();

    // Where each pixel's middle falls on the heart, which is a little
    // wider than it is tall and reaches from about one below its middle to
    // a quarter more than one above.
    const auto inside = [this](int i, int j) {
        if (i < 0 || j < 0 || i >= m_across || j >= m_down) {
            return false;
        }
        const qreal u = ((i + 0.5) / m_across - 0.5) * 2.0 * 1.18;
        const qreal v = 1.3 - (j + 0.5) / m_down * 2.36;
        return heartAt(u, v) <= 0.0;
    };

    for (int j = 0; j < m_down; ++j) {
        for (int i = 0; i < m_across; ++i) {
            if (!inside(i, j)) {
                continue;
            }

            Pixel pixel;
            pixel.homeX = i + 0.5 - m_across / 2.0;
            pixel.homeY = j + 0.5 - m_down / 2.0;
            pixel.x = pixel.homeX;
            pixel.y = pixel.homeY;

            const bool outline =
                !inside(i - 1, j) || !inside(i + 1, j) || !inside(i, j - 1) || !inside(i, j + 1);
            const bool nearOutline = !inside(i - 2, j) || !inside(i + 2, j) ||
                                     !inside(i, j - 2) || !inside(i, j + 2);

            // In the heart's own terms, nought to one across and down.
            const qreal across = (i + 0.5) / m_across;
            const qreal down = (j + 0.5) / m_down;

            if (outline) {
                pixel.shade = kOutline;
            } else if (std::hypot((across - 0.28) * 1.0, (down - 0.27) * 1.1) < 0.085) {
                // A highlight on the upper left lobe, the light's one
                // reflection: what makes a flat shape a round one.
                pixel.shade = kHighlight;
            } else if ((across - 0.5) * 0.9 + (down - 0.5) > 0.36) {
                // And a shadow towards the lower right, away from it.
                pixel.shade = kShadow;
            } else if ((across - 0.5) * 0.9 + (down - 0.5) > 0.25 && (i + j) % 2 == 0) {
                // Between the two, every other pixel: the chequer pixel art
                // shades a curve with when it has no colours to spare.
                pixel.shade = kShadow;
            } else if (std::hypot((across - 0.28) * 1.0, (down - 0.27) * 1.1) < 0.14 &&
                       (i + j) % 2 == 0) {
                // And the highlight let go of the same way.
                pixel.shade = kHighlight;
            } else {
                pixel.shade = kBody;
            }

            // Sparks leave from the edge and the ring just inside it.
            pixel.edge = outline || nearOutline;

            m_pixels.push_back(pixel);
        }
    }

    m_top = 0.0;
    m_bottom = 0.0;
    for (const Pixel& pixel : m_pixels) {
        m_top = std::min(m_top, pixel.homeY - 0.5);
        m_bottom = std::max(m_bottom, pixel.homeY + 0.5);
    }
}

qreal PixelHeart::random() {
    // xorshift: the same sparks every time for the same music, which is
    // what a test needs and nobody watching can tell.
    m_seed ^= m_seed << 13U;
    m_seed ^= m_seed >> 17U;
    m_seed ^= m_seed << 5U;
    return (m_seed & 0xffffffU) / static_cast<qreal>(0x1000000U);
}

void PixelHeart::advance(const core::RhythmFrame& frame, bool active, int elapsedMs) {
    if (elapsedMs <= 0) {
        return;
    }

    const qreal seconds = std::min(elapsedMs / 1000.0, 0.25);

    const qreal heardBeat = active ? std::clamp<qreal>(frame.beatStrength, 0.0, 1.0) : 0.0;
    const core::MusicState heard = active ? frame.music : core::MusicState{};
    const bool fed = active && (frame.bass > kQuiet || frame.mid > kQuiet ||
                                frame.treble > kQuiet || heardBeat > kQuiet);
    const bool playing = active && (!heard.silent || fed);

    m_presence = towards(m_presence, playing ? 1.0 : 0.0, playing ? 0.3 : 1.2, seconds);
    m_intensity =
        towards(m_intensity, std::clamp<qreal>(heard.intensity, 0.0, 1.0), 0.5, seconds);

    const qreal heardKick = active ? std::clamp<qreal>(frame.kick, 0.0, 1.0) : 0.0;
    const qreal heardSnare = active ? std::clamp<qreal>(frame.snare, 0.0, 1.0) : 0.0;
    const qreal heardHat = active ? std::clamp<qreal>(frame.hat, 0.0, 1.0) : 0.0;

    // Whether the drums are being told apart at all. A source that only
    // knows the beat -- the invented one, or an older one -- still moves
    // the heart through the beat alone.
    if (heardKick > 0.0 || heardSnare > 0.0 || heardHat > 0.0) {
        m_drumsHeardFor = 2.0;
    } else {
        m_drumsHeardFor = std::max(0.0, m_drumsHeardFor - seconds);
    }
    const bool drums = m_drumsHeardFor > 0.0;

    // The swell follows what is heard directly -- the kick above all, and a
    // little of the bass under it -- like the ink's core: up in the very
    // frame, down after. The kick is what a heartbeat sounds like.
    const qreal heardLow = active ? std::clamp<qreal>(frame.bass, 0.0, 1.0) : 0.0;
    const qreal swellWith = drums ? std::max({heardKick, heardBeat * 0.6, heardLow * 0.4})
                                  : std::max(heardBeat, heardLow * 0.45);
    m_pulse = followed(m_pulse, playing ? swellWith : 0.0, kPulseFallsSeconds, seconds);

    const auto landed = [](qreal now, qreal before) {
        return now >= kBeatFrom && now > before + kBeatRise;
    };

    const bool beatLanded = landed(heardBeat, m_lastBeat);
    const bool kickLanded = landed(heardKick, m_lastKick);
    const bool snareLanded = landed(heardSnare, m_lastSnare);
    const bool hatLanded = landed(heardHat, m_lastHat);
    m_lastBeat = heardBeat;
    m_lastKick = heardKick;
    m_lastSnare = heardSnare;
    m_lastHat = heardHat;

    const qreal heardDrop = std::clamp<qreal>(heard.drop, 0.0, 1.0);
    const bool dropped = heardDrop > kDropFrom && m_lastDrop <= kDropFrom;
    m_lastDrop = heardDrop;

    if (playing && dropped) {
        strike(1.0, true);
    } else if (playing && drums) {
        // Each drum its own thing, so the eye can follow the pattern: the
        // kick shakes the edge, the snare throws pixels off it, the hi-hat
        // strikes small glints.
        if (snareLanded) {
            strike(heardSnare, false);
        } else if (kickLanded) {
            shake(heardKick * 0.7);
        }
        if (kickLanded) {
            m_flash = std::max(m_flash, heardKick);
        }
        if (hatLanded) {
            glint(heardHat);
        }
    } else if (playing && beatLanded) {
        strike(heardBeat, false);
        m_flash = std::max(m_flash, heardBeat * 0.8);
    }

    // How full: how loud it is now beside the loudest lately, which is
    // remembered long enough that a verse is lower than the chorus before
    // it. Silence empties it.
    const qreal loudness = playing ? std::clamp<qreal>(heard.intensity, 0.0, 1.0) : 0.0;
    m_loudest = std::max(loudness, m_loudest * std::exp(-seconds / kLoudestForgottenSeconds));
    const qreal share = m_loudest > 0.02 ? std::clamp<qreal>(loudness / m_loudest, 0.0, 1.0) : 0.0;
    m_fullness = towards(m_fullness, share, share > m_fullness ? 0.12 : 0.6, seconds);

    // A thin, steady trickle of sparks while the music is loud, so the
    // heart gives off something between beats too.
    if (playing) {
        m_trickle += m_settings.sparks * m_intensity * 7.0 * seconds;
        const int now = static_cast<int>(m_trickle);
        if (now > 0) {
            m_trickle -= now;
            launch(now, 3.0);
        }
    }

    // Its own beat, as the music fades away: soft, slow, and two of them,
    // the way a heart sounds.
    const qreal resting = 1.0 - m_presence;
    if (resting > 0.05) {
        const qreal before = m_restingPhase;
        m_restingPhase = std::fmod(m_restingPhase + seconds / kRestingBeatSeconds, 1.0);

        const bool wrapped = m_restingPhase < before;
        const bool second = before < kSecondBeatAt && m_restingPhase >= kSecondBeatAt;

        if (wrapped) {
            m_swellSpeed += 3.2 * resting;
            if (m_settings.sparks > 0.0 && random() < 0.35 * m_settings.sparks) {
                launch(1, 1.5);
            }
        } else if (second) {
            m_swellSpeed += 1.9 * resting;
        }
    }

    qreal left = seconds;
    while (left > 0.0) {
        const qreal slice = std::min(left, kLongestStep);
        step(slice);
        left -= slice;
    }
}

void PixelHeart::glint(qreal strength) {
    // A few small bright pixels off the edge, quick and short-lived: the
    // hi-hat is the finest thing in the rhythm and should look it.
    const int count = static_cast<int>(std::lround(m_settings.sparks * (1.0 + 3.0 * strength)));
    const std::size_t before = m_sparks.size();
    launch(count, 6.0 + 4.0 * strength, false);
    for (std::size_t index = before; index < m_sparks.size(); ++index) {
        Spark& spark = m_sparks[index];
        spark.small = true;
        spark.shade = kHighlight;
        spark.life = 0.25 + 0.3 * random();
    }
}

void PixelHeart::shake(qreal strength) {
    const qreal kick = m_settings.kick * strength;
    if (kick <= 0.0) {
        return;
    }

    for (Pixel& pixel : m_pixels) {
        if (!pixel.edge) {
            continue;
        }
        const qreal fromMiddleX = pixel.homeX;
        const qreal fromMiddleY = pixel.homeY + 0.08 * m_down;
        const qreal far = std::max(std::hypot(fromMiddleX, fromMiddleY), 0.5);
        const qreal how = kick * (2.0 + 4.0 * random());

        pixel.x += fromMiddleX / far * how * 0.06;
        pixel.y += fromMiddleY / far * how * 0.06;
        pixel.vx += fromMiddleX / far * how * 0.6;
        pixel.vy += fromMiddleY / far * how * 0.6;
    }
}

void PixelHeart::strike(qreal strength, bool dropped) {
    // The whole heart swells with what is heard (see advance); a drop
    // gives it one great push on top, the one thing allowed to linger.
    if (dropped) {
        m_swellSpeed += 9.0 * strength;
    }

    // Its pixels are thrown out from its middle, most of them hardly at all
    // and a few a good way, the edge more than the inside -- the heart
    // shakes with the beat and is still a heart.
    const qreal kick = m_settings.kick * strength * (dropped ? 2.6 : 1.0);

    if (kick > 0.0) {
        for (Pixel& pixel : m_pixels) {
            const qreal fromMiddleX = pixel.homeX;
            const qreal fromMiddleY = pixel.homeY + 0.08 * m_down;
            const qreal far = std::max(std::hypot(fromMiddleX, fromMiddleY), 0.5);

            // The inside hardly moves on its own: shaken pixel by pixel
            // it opened up into a grid of cracks, and the heart looked
            // broken rather than beating. The edge is what shakes.
            const qreal r = random();
            const qreal own = pixel.edge ? 1.3 : 0.18;
            const qreal how = kick * (2.5 + 13.0 * r * r * r) * own;

            const qreal wobbleX = (random() - 0.5) * kick * 2.0 * own;
            const qreal wobbleY = (random() - 0.5) * kick * 2.0 * own;

            // Out at once, in the frame the beat is heard, and still moving
            // outwards: thrown only, a pixel took a seventh of a second to
            // get anywhere and the beat had been and gone.
            pixel.x += (fromMiddleX / far * how + wobbleX) * 0.06;
            pixel.y += (fromMiddleY / far * how + wobbleY) * 0.06;
            pixel.vx += fromMiddleX / far * how * 0.6 + wobbleX;
            pixel.vy += fromMiddleY / far * how * 0.6 + wobbleY;
        }
    }

    // And some of its edge flies off.
    const int count = static_cast<int>(
        std::lround(m_settings.sparks * (dropped ? 140.0 : 4.0 + 18.0 * strength)));
    launch(count, dropped ? 14.0 : 7.0 + 5.0 * strength);
}

void PixelHeart::launch(int count, qreal speed, bool takesThePixel) {
    if (count <= 0 || m_pixels.empty()) {
        return;
    }

    const int mostAway = static_cast<int>(kMostAway * static_cast<qreal>(m_pixels.size()));
    int away = static_cast<int>(
        std::count_if(m_pixels.cbegin(), m_pixels.cend(), [](const Pixel& p) { return p.away > 0.0; }));

    for (int n = 0; n < count; ++n) {
        if (static_cast<int>(m_sparks.size()) >= kMostSparks) {
            break;
        }

        // A pixel of the edge that is still there, found by a few tries.
        Pixel* from = nullptr;
        for (int attempt = 0; attempt < 8; ++attempt) {
            Pixel& candidate =
                m_pixels[static_cast<std::size_t>(random() * static_cast<qreal>(m_pixels.size())) %
                         m_pixels.size()];
            if (candidate.edge && candidate.away <= 0.0) {
                from = &candidate;
                break;
            }
        }

        if (from == nullptr) {
            continue;
        }

        Spark spark;
        spark.x = from->x;
        spark.y = from->y;

        const qreal outX = from->homeX;
        const qreal outY = from->homeY + 0.08 * m_down;
        const qreal far = std::max(std::hypot(outX, outY), 0.5);
        const qreal fast = speed * (0.5 + 0.9 * random());

        spark.vx = outX / far * fast + (random() - 0.5) * speed * 0.6;
        spark.vy = outY / far * fast + (random() - 0.5) * speed * 0.6 - 1.5;
        spark.life = 0.8 + 1.1 * random();

        // Sparks are the bright pixels: the body, and now and then the
        // highlight, never the dark outline they mostly come from.
        spark.shade = random() < 0.3 ? kHighlight : kBody;

        m_sparks.push_back(spark);

        // The pixel itself has gone with it, while there is heart enough
        // left; past that the spark is only given off.
        if (takesThePixel && away < mostAway) {
            from->away = kAwayAtLeast + (kAwayAtMost - kAwayAtLeast) * random() + kRegrows;
            ++away;
        }
    }
}

void PixelHeart::step(qreal seconds) {
    m_flash *= std::exp(-seconds / kFlashFadesSeconds);
    if (m_flash < 0.01) {
        m_flash = 0.0;
    }

    m_swellSpeed += (-kSwellStiffness * m_swell - kSwellDamping * m_swellSpeed) * seconds;
    m_swell += m_swellSpeed * seconds;

    for (Pixel& pixel : m_pixels) {
        const qreal ax =
            -kPixelStiffness * (pixel.x - pixel.homeX) - kPixelDamping * pixel.vx;
        const qreal ay =
            -kPixelStiffness * (pixel.y - pixel.homeY) - kPixelDamping * pixel.vy;
        pixel.vx += ax * seconds;
        pixel.vy += ay * seconds;
        pixel.x += pixel.vx * seconds;
        pixel.y += pixel.vy * seconds;

        if (pixel.away > 0.0) {
            pixel.away = std::max(0.0, pixel.away - seconds);
        }
    }

    const qreal drag = std::exp(-kSparkDrag * seconds);
    for (Spark& spark : m_sparks) {
        spark.vy -= kSparkLift * seconds;
        spark.vx *= drag;
        spark.vy *= drag;
        spark.x += spark.vx * seconds;
        spark.y += spark.vy * seconds;
        spark.age += seconds;
    }

    m_sparks.erase(std::remove_if(m_sparks.begin(),
                                  m_sparks.end(),
                                  [](const Spark& s) { return s.age >= s.life; }),
                   m_sparks.end());
}

int PixelHeart::across() const {
    return m_across;
}

int PixelHeart::down() const {
    return m_down;
}

int PixelHeart::pixelCount() const {
    return static_cast<int>(m_pixels.size());
}

int PixelHeart::sparkCount() const {
    return static_cast<int>(m_sparks.size());
}

qreal PixelHeart::furthestOut() const {
    qreal furthest = 0.0;
    for (const Pixel& pixel : m_pixels) {
        furthest = std::max(furthest, std::hypot(pixel.x - pixel.homeX, pixel.y - pixel.homeY));
    }
    return furthest;
}

qreal PixelHeart::swell() const {
    return 1.0 + kSwellSize * std::clamp<qreal>(std::max(m_swell, m_pulse), -0.5, 1.5);
}

qreal PixelHeart::flash() const {
    return m_flash;
}

qreal PixelHeart::fullness() const {
    return m_settings.fill ? m_fullness : 1.0;
}

QList<qreal> PixelHeart::squares() const {
    QList<qreal> list;
    list.reserve(static_cast<qsizetype>((m_pixels.size() + m_sparks.size()) * kNumbersPerSquare));

    // At the heart's own size: the swell is the drawer's to apply, in whole
    // screen pixels.
    const qreal grown = 1.0;

    // Where a filling heart is full up to, from its point; above it the
    // inside is faint and the outline stays.
    const qreal fullFrom = m_bottom - (m_bottom - m_top) * fullness();

    // The inside first and a little over its size, so what little it moves
    // never opens a gap between two of its pixels; then the edge over it,
    // at its true size, which is where the heart's outline is.
    for (const bool edges : {false, true}) {
        for (const Pixel& pixel : m_pixels) {
            if (pixel.edge != edges) {
                continue;
            }

            qreal there = 1.0;
            if (pixel.away > 0.0) {
                // Gone, and then growing back over its last moments.
                there = pixel.away > kRegrows ? 0.0 : 1.0 - pixel.away / kRegrows;
            }
            if (there <= 0.0) {
                continue;
            }

            // Faint where it is empty, and at its true size there: faint
            // squares overlapping draw a grid where they cross.
            const bool empty = pixel.shade != kOutline && pixel.homeY < fullFrom;
            if (empty) {
                there *= kEmptyShows;
            }

            const qreal side = edges || empty ? grown : grown * 1.15;
            list << pixel.x * grown << pixel.y * grown << side << pixel.shade << there;
        }
    }

    for (const Spark& spark : m_sparks) {
        const qreal t = spark.age / spark.life;

        // Pixel art does not fade smoothly or shrink smoothly: a spark is a
        // whole pixel, then half of one, and blinks out at the end.
        const qreal side = spark.small ? 0.5 : (t < 0.45 ? 1.0 : 0.5);
        const qreal there = t < 0.75 ? 1.0 : (t < 0.88 ? 0.6 : 0.3);

        // On the heart's own grid, in steps of the spark's own size, so it
        // hops from pixel to pixel the way pixel art moves.
        const qreal x = std::round(spark.x * grown / side) * side;
        const qreal y = std::round(spark.y * grown / side) * side;

        list << x << y << side * grown << spark.shade << there;
    }

    return list;
}

bool PixelHeart::isAtRest() const {
    // Never quite: with the music stopped it still beats on its own.
    return m_pixels.empty();
}

}  // namespace lw::style
