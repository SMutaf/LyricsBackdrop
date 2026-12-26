#include "view/fish_item.h"

#include "view/spectrum_light_item.h"
#include "view/wallpaper_picture.h"

#include <QCoreApplication>
#include <QImage>
#include <QMetaObject>
#include <QPointer>
#include <QThreadPool>
#include <QVector4D>

#include <algorithm>
#include <cmath>
#include <numbers>

namespace lw::view {
namespace {

using Spot = FlatShapes::Spot;
using Rib = FlatShapes::Rib;

constexpr qreal kPi = std::numbers::pi;

[[nodiscard]] qreal held(qreal value, qreal least = 0.0, qreal most = 1.0) {
    return std::clamp(value, least, most);
}

[[nodiscard]] qreal mixed(qreal from, qreal to, qreal share) {
    return from + (to - from) * share;
}

[[nodiscard]] qreal softly(qreal from, qreal to, qreal value) {
    const qreal k = held((value - from) / (to - from));
    return k * k * (3.0 - 2.0 * k);
}

// As if drawn from a hat, and always the same for the same question.
[[nodiscard]] qreal drawn(qreal n) {
    const qreal value = std::sin(n * 127.1 + 11.7) * 43758.5453;
    return value - std::floor(value);
}

// --- how it swims -------------------------------------------------------------

// Seconds from one push of the tail to the next: one push and a long glide.
constexpr qreal kStroke = 5.2;
constexpr qreal kTurn = 2.0 * kPi / kStroke;

// How far along its way it is by then.
[[nodiscard]] qreal gone(qreal t) {
    return t + 0.50 * std::sin(kTurn * t) / kTurn + 0.17 * std::sin(2.0 * kTurn * t - 0.5) / (2.0 * kTurn) +
           0.16 * std::sin(0.41 * t + 1.0) / 0.41;
}

// How hard it is pushing, and where the wave that does it has got to.
[[nodiscard]] qreal push(qreal t) {
    return held(0.5 + 0.5 * std::cos(kTurn * t + 0.55) + 0.12 * std::cos(2.0 * kTurn * t));
}
[[nodiscard]] qreal beat(qreal t) {
    return 2.15 * t + 1.15 * std::sin(kTurn * t + 0.3) / kTurn;
}

struct Way {
    qreal across = 1.0;
    qreal up = 1.0;
    qreal pace = 0.25;
    bool upright = false;

    // From the middle of its way, with up as more. An eight lying on its side
    // that never closes quite where it did before.
    [[nodiscard]] Spot at(qreal t) const {
        const qreal s = gone(t) * pace + 0.4;
        const qreal late = 0.12 * std::sin(0.37 * s + 0.5);
        const qreal one = 0.93 * std::sin(s) + 0.05 * std::sin(0.33 * s + 1.1);
        const qreal two = 0.76 * std::sin(2.0 * s + late) + 0.24 * std::sin(0.27 * s + 2.0);
        return upright ? Spot{across * two, up * one} : Spot{across * one, up * two};
    }
};

// --- its back -------------------------------------------------------------------

// How finely it is known, and how many body lengths of it, the tail included.
constexpr int kPlaces = 72;
constexpr qreal kReach = 2.25;

struct Back {
    qreal length = 1.0;
    qreal t = 0.0;
    qreal beaten = 0.0;

    // How hard it is turning, to its left more than nothing, and how far its
    // fins are open: in the glide, and folded in the push.
    qreal bend = 0.0;
    qreal open = 0.0;

    std::array<Spot, kPlaces> places{};
    std::array<Spot, kPlaces> on{};
    std::array<Spot, kPlaces> aside{};

    // Which way is on there.
    [[nodiscard]] Spot onAt(qreal along) const {
        const qreal x = held(along / kReach, 0.0, 0.9999) * (kPlaces - 1);
        const auto i = static_cast<std::size_t>(x);
        const qreal f = x - static_cast<qreal>(i);
        const Spot way{mixed(on[i].x, on[i + 1].x, f), mixed(on[i].y, on[i + 1].y, f)};
        const qreal much = std::max(1e-6, std::hypot(way.x, way.y));
        return {way.x / much, way.y / much};
    }

    // The place that many body lengths back from the snout and that many to
    // the side.
    [[nodiscard]] Spot at(qreal along, qreal side = 0.0) const {
        const qreal x = held(along / kReach, 0.0, 0.9999) * (kPlaces - 1);
        const auto i = static_cast<std::size_t>(x);
        const qreal f = x - static_cast<qreal>(i);
        const Spot& p = places[i];
        const Spot& q = places[i + 1];
        const Spot& a = aside[i];
        const Spot& b = aside[i + 1];
        return {mixed(p.x, q.x, f) + mixed(a.x, b.x, f) * side * length,
                mixed(p.y, q.y, f) + mixed(a.y, b.y, f) * side * length};
    }
};

// Which way is on at each of those places, and which is aside of it.
void directions(const std::array<Spot, kPlaces>& places,
                std::array<Spot, kPlaces>& on,
                std::array<Spot, kPlaces>& aside) {
    for (std::size_t i = 0; i < kPlaces; ++i) {
        const Spot& a = places[i > 0 ? i - 1 : 0];
        const Spot& b = places[std::min<std::size_t>(kPlaces - 1, i + 1)];
        const qreal far = std::hypot(a.x - b.x, a.y - b.y);
        const qreal over = far > 0.0 ? 1.0 / far : 1.0;
        on[i] = {(a.x - b.x) * over, (a.y - b.y) * over};
        aside[i] = {-on[i].y, on[i].x};
    }
}

[[nodiscard]] Back backAt(qreal t, const Way& way, qreal length) {
    Back back;
    back.length = length;
    back.t = t;
    back.beaten = beat(t);
    back.open = 1.0 - push(t - 0.25);

    // Back along the way it came, a step of the same length each time.
    const qreal step = kReach * length / (kPlaces - 1);
    std::array<Spot, kPlaces> rail{};
    std::size_t many = 0;
    Spot from = way.at(t);
    rail[many++] = from;
    qreal left = 0.0;
    for (int i = 1; many < kPlaces && i < 2000; ++i) {
        const Spot to = way.at(t - i * 0.03);
        const qreal far = std::hypot(to.x - from.x, to.y - from.y);
        qreal run = step - left;
        while (run <= far && many < kPlaces) {
            const qreal f = run / far;
            rail[many++] = {mixed(from.x, to.x, f), mixed(from.y, to.y, f)};
            run += step;
        }
        left = std::fmod(left + far, step);
        from = to;
    }
    while (many < kPlaces) {
        rail[many] = rail[many - 1];
        ++many;
    }

    std::array<Spot, kPlaces> on{};
    std::array<Spot, kPlaces> aside{};
    directions(rail, on, aside);

    // The wave that runs down it: nearly nothing at the head, most in the
    // tail, and later there.
    for (std::size_t i = 0; i < kPlaces; ++i) {
        const qreal d = static_cast<qreal>(i) / (kPlaces - 1) * kReach;
        const qreal much = (d < 1.0 ? 0.016 - 0.05 * d + 0.118 * d * d : 0.084 + 0.10 * (d - 1.0)) *
                           mixed(0.34, 1.08, push(t - d * 0.55));
        const qreal off = much * std::sin(back.beaten - d * 4.6) * length;
        back.places[i] = {rail[i].x + aside[i].x * off, rail[i].y + aside[i].y * off};
    }
    directions(back.places, back.on, back.aside);

    const Spot& head = back.on[4];
    const Spot& middle = back.on[28];
    back.bend = held((middle.x * head.y - middle.y * head.x) * 1.1, -1.0, 1.0);
    return back;
}

// --- what hangs on it ------------------------------------------------------------

// Half as wide as its body is there: narrow at the snout, widest behind it, and
// thin where the tail begins.
[[nodiscard]] qreal girth(qreal along) {
    constexpr std::array<qreal, 12> kWide = {0.0,   0.031, 0.062, 0.091, 0.115, 0.134,
                                             0.143, 0.136, 0.110, 0.073, 0.041, 0.029};
    const qreal x = std::sqrt(held(along / 1.12)) * 11.0;
    const int i = std::min(10, static_cast<int>(x));
    const qreal f = x - i;
    const auto of = [&kWide](int k) { return kWide[static_cast<std::size_t>(std::clamp(k, 0, 11))]; };
    const qreal a = i > 0 ? of(i - 1) : -of(1);
    const qreal p = of(i);
    const qreal q = of(i + 1);
    const qreal e = of(i + 2);
    return std::max(0.0, p + 0.5 * f *
                                 (q - a + f * (2.0 * a - 5.0 * p + 4.0 * q - e + f * (3.0 * (p - q) + e - a))));
}

// A line that grows out of the body and streams back from there, bent by the way
// its back is bent at each place along it. It keeps its length whichever side of a
// turn it is on: laid beside the back instead, one inside a turn would double up.
class Frond {
public:
    // From the root on, `off(v)` is how far back and to the side it would be if the
    // fish swam straight, in body lengths, v from nothing to one.
    template <typename Off>
    Frond(const Back& back, const Spot& root, qreal along, Off off) {
        Spot at = root;
        Spot last = off(0.0);
        m_places[0] = at;
        for (std::size_t i = 1; i < m_places.size(); ++i) {
            const Spot next = off(static_cast<qreal>(i) / (m_places.size() - 1));
            const Spot on = back.onAt(along + (last.x + next.x) * 0.5);
            const qreal x = (next.x - last.x) * back.length;
            const qreal y = (next.y - last.y) * back.length;
            at = {at.x - on.x * x - on.y * y, at.y - on.y * x + on.x * y};
            m_places[i] = at;
            last = next;
        }
    }

    [[nodiscard]] Spot at(qreal v) const {
        const qreal x = held(v, 0.0, 0.9999) * static_cast<qreal>(m_places.size() - 1);
        const auto i = static_cast<std::size_t>(x);
        const qreal f = x - static_cast<qreal>(i);
        // Round through the places rather than straight from one to the next.
        const auto of = [this](std::size_t k) { return m_places[std::min(k, m_places.size() - 1)]; };
        const Spot a = i > 0 ? of(i - 1) : of(0);
        const Spot p = of(i);
        const Spot q = of(i + 1);
        const Spot e = of(i + 2);
        const auto through = [f](qreal a_, qreal p_, qreal q_, qreal e_) {
            return p_ + 0.5 * f * (q_ - a_ + f * (2.0 * a_ - 5.0 * p_ + 4.0 * q_ - e_ + f * (3.0 * (p_ - q_) + e_ - a_)));
        };
        return {through(a.x, p.x, q.x, e.x), through(a.y, p.y, q.y, e.y)};
    }

private:
    std::array<Spot, 33> m_places{};
};

// A ray of the tail: which one, from one side to the other. It opens in the glide.
[[nodiscard]] Frond ray(const Back& back, qreal which, qreal reach) {
    constexpr qreal kRoot = 0.985;
    const qreal open = 0.62 + 0.38 * back.open;
    const auto late = [&back, which](qreal v) {
        return std::sin(back.beaten - 4.4 - 2.6 * v + which * 0.9) * 0.040 * v * (0.6 + v);
    };
    return Frond(back, back.at(kRoot, which * 0.026), kRoot, [&](qreal v) {
        const qreal angle = which * open * (0.62 + 0.62 * v);
        return Spot{v * reach * std::cos(angle), which * -0.026 * v + v * reach * std::sin(angle) * 0.92 + late(v)};
    });
}

// A fin: on which side, and how far back it grows. It folds in the push and spreads
// in the turn.
[[nodiscard]] Frond fin(const Back& back, qreal side, qreal along, qreal reach, qreal lean) {
    const qreal open = held(0.30 + 0.62 * back.open + 0.45 * side * back.bend, 0.10, 1.15);
    return Frond(back, back.at(along, side * girth(along) * 0.80), along, [&](qreal v) {
        const qreal angle = (lean + 0.95 * open) * (1.0 - 0.42 * v);
        const qreal flap = 0.05 * std::sin(back.t * 1.35 + side * 0.7 - v * 1.8) * v;
        return Spot{v * reach * std::cos(angle), side * (v * reach * std::sin(angle) + flap)};
    });
}

struct Ink {
    Tint colour;
    qreal alpha = 1.0;
};

// Hands bands to be drawn with the light there on them.
template <typename Lay>
class Brush {
public:
    explicit Brush(Lay lay) : m_lay(std::move(lay)) {}

    // Through `places(u)`, `wide(u)` to each side, in `ink(u)`, u from nothing
    // to one in so many steps, which are shorter towards the ends, where it comes
    // to a point.
    template <typename Places, typename Wide, typename Paint>
    void stroke(int steps, Places places, Wide wide, Paint ink) {
        m_ribs.clear();
        for (int i = 0; i <= steps; ++i) {
            const qreal u = 0.5 - 0.5 * std::cos(kPi * i / steps);
            const Ink there = ink(u);
            m_ribs.push_back({places(u), wide(u), there.colour, there.alpha});
        }
        m_lay(m_ribs);
    }

    // One pointed at both ends, widest where `most` says.
    template <typename Places>
    void leaf(int steps, Places places, qreal wide, qreal most, const Ink& ink) {
        const qreal bent = std::log(0.5) / std::log(most);
        stroke(
            steps, places,
            [&](qreal u) {
                return wide * std::pow(std::max(0.0, std::sin(kPi * std::pow(u, bent))), 0.82);
            },
            [&](qreal) { return ink; });
    }

private:
    Lay m_lay;
    std::vector<Rib> m_ribs;
};

// The six shades it is drawn in, from its three colours.
struct Shades {
    Tint deep;
    Tint body;
    Tint between;
    Tint fins;
    Tint tips;
    Tint pale;
};

[[nodiscard]] Tint asLight(const QColor& colour) {
    const auto light = [](float value) { return std::pow(value, 2.2F); };
    return {light(colour.redF()), light(colour.greenF()), light(colour.blueF())};
}

[[nodiscard]] Shades shadesOf(const QColor& body, const QColor& fins, const QColor& tips) {
    const Tint own = asLight(body);
    return {{own.red * 0.12F, own.green * 0.12F, own.blue * 0.17F},
            own,
            asLight(lightBetween(body, fins, 0.26)),
            asLight(fins),
            asLight(tips),
            blended(own, {1.0F, 1.0F, 1.0F}, 0.34)};
}

template <typename Lay>
void leaves(Brush<Lay>& brush, const Back& back, const Shades& in) {
    const qreal size = back.length;
    struct Tail {
        qreal which;
        qreal reach;
        const Tint& colour;
    };
    for (const Tail& one : {Tail{-1.0, 0.92, in.fins}, Tail{1.0, 0.92, in.fins}, Tail{-0.66, 1.02, in.tips},
                            Tail{0.66, 1.02, in.tips}, Tail{-0.33, 0.98, in.between},
                            Tail{0.33, 0.98, in.between}, Tail{0.0, 0.88, in.fins}}) {
        const Frond line = ray(back, one.which, one.reach);
        brush.leaf(56, [&](qreal v) { return line.at(v); }, 0.150 * size, 0.60, {one.colour, 0.62});
    }
    for (const qreal side : {-1.0, 1.0}) {
        const Frond hind = fin(back, side, 0.56, 0.42, 0.10);
        const Frond fore = fin(back, side, 0.29, 0.60, 0.28);
        const Frond first = fin(back, side, 0.25, 0.44, 0.62);
        brush.leaf(36, [&](qreal v) { return hind.at(v); }, 0.060 * size, 0.55, {in.tips, 0.66});
        brush.leaf(44, [&](qreal v) { return fore.at(v); }, 0.100 * size, 0.60, {in.fins, 0.62});
        brush.leaf(40, [&](qreal v) { return first.at(v); }, 0.078 * size, 0.58, {in.between, 0.66});
    }
    brush.stroke(
        80, [&](qreal u) { return back.at(u * 1.14); },
        [&](qreal u) { return size * girth(u * 1.12) * 1.10 * std::sqrt(held((1.0 - u) * 7.0)); },
        [&](qreal) { return Ink{in.body, 0.97}; });
    brush.leaf(56, [&](qreal u) { return back.at(0.07 + u * 0.96, 0.062 * (1.0 - 0.6 * u)); }, 0.056 * size,
               0.36, {in.deep, 0.60});
    brush.leaf(48, [&](qreal u) { return back.at(0.17 + u * 0.80, -0.052 * (1.0 - 0.7 * u)); }, 0.036 * size,
               0.36, {in.tips, 0.95});
}

template <typename Lay>
void paper(Brush<Lay>& brush, const Back& back, const Shades& in) {
    const qreal size = back.length;
    constexpr std::array<qreal, 5> kReaches = {0.74, 0.90, 1.02, 1.04, 0.90};
    for (const qreal side : {-1.0, 1.0}) {
        for (std::size_t i = 0; i < kReaches.size(); ++i) {
            const qreal which = side * (0.16 + static_cast<qreal>(i) * 0.21);
            const Frond line = ray(back, which, kReaches[i]);
            brush.stroke(
                52, [&](qreal v) { return line.at(v); },
                [&](qreal u) {
                    return size * (0.030 + 0.042 * softly(0.0, 0.75, u)) * std::sqrt(held((1.0 - u) * 9.0));
                },
                [&](qreal) { return Ink{in.fins, 1.0}; });
        }
    }
    for (const qreal side : {-1.0, 1.0}) {
        for (std::size_t i = 0; i < kReaches.size(); ++i) {
            const qreal which = side * (0.16 + static_cast<qreal>(i) * 0.21);
            const Frond line = ray(back, which, kReaches[i]);
            brush.leaf(24, [&](qreal v) { return line.at(0.52 + 0.36 * v); }, 0.0165 * size, 0.62, {i % 2 == 1 ? in.tips : in.deep, 1.0});
        }
    }
    for (const qreal side : {-1.0, 1.0}) {
        for (int i = 0; i < 3; ++i) {
            const Frond line = fin(back, side, 0.25 + i * 0.05, 0.50 - i * 0.10, 0.62 - i * 0.26);
            brush.stroke(
                40, [&](qreal v) { return line.at(v); },
                [&](qreal u) { return size * (0.024 + 0.026 * u) * std::sqrt(held((1.0 - u) * 8.0)); },
                [&](qreal) { return Ink{in.tips, 1.0}; });
        }
    }
    brush.stroke(
        88, [&](qreal u) { return back.at(u * 1.15); },
        [&](qreal u) { return size * girth(u * 1.12) * 1.14 * std::sqrt(held((1.0 - u) * 8.0)); },
        [&](qreal) { return Ink{in.body, 1.0}; });
    for (int i = 0; i < 9; ++i) {
        const qreal along = 0.20 + i * 0.088;
        const qreal half = girth(along) * 0.86;
        brush.stroke(
            24,
            [&](qreal u) {
                const qreal y = u * 2.0 - 1.0;
                return back.at(along + 0.085 * y * y, y * half);
            },
            [&](qreal u) { return size * 0.0175 * std::pow(std::max(0.0, std::sin(kPi * u)), 0.7); },
            [&](qreal) { return Ink{i % 3 == 1 ? in.tips : in.deep, 1.0}; });
    }
}

template <typename Lay>
void threads(Brush<Lay>& brush, const Back& back, const Shades& in) {
    constexpr int kThreads = 33;
    const qreal thick = back.length / 0.56;
    for (int i = 0; i <= kThreads; ++i) {
        const qreal g = static_cast<qreal>(i) / kThreads * 2.0 - 1.0;
        const qreal k = std::abs(g);
        const qreal side = g < 0.0 ? -1.0 : 1.0;
        const qreal q = drawn(i * 7 + 5);
        const Tint skin = blended(blended(in.body, in.between, softly(0.1, 0.9, k)), in.pale, 0.10 + 0.25 * q);

        if (k > 0.70) {
            // These leave the body and stream beside it.
            const Tint fire = blended(in.fins, in.tips, q);
            const qreal e = (k - 0.70) / 0.30;
            for (int z = 0; z < 3; ++z) {
                const qreal from = mixed(0.56, 0.22, e) + z * 0.035;
                const qreal reach = mixed(0.50, 0.80, e) * (0.90 + 0.16 * drawn(i * 3 + z));
                const qreal open = 0.52 + 0.48 * back.open + 0.32 * side * back.bend;
                const qreal at = from / (from + reach);
                brush.stroke(
                    44,
                    [&](qreal u) {
                        const qreal d = u * (from + reach);
                        const qreal v = held((d - from) / reach);
                        const qreal body = mixed(girth(d) * k, girth(from) * k, softly(0.0, 0.2, v));
                        const qreal out = open * mixed(0.17, 0.36, e) * (1.0 - z * 0.20) * std::pow(v, 1.3) *
                                          (1.0 - 0.28 * v);
                        return back.at(d, side * (body + out) +
                                              0.045 * v * std::sin(back.beaten - 3.2 - v * 3.4 + z * 0.5));
                    },
                    [&](qreal u) {
                        if (z > 0 && u < at * 0.94) {
                            return 0.0;
                        }
                        return thick * mixed(0.0016, mixed(0.0034, 0.0050, q), std::sin(kPi * std::pow(u, 0.8)));
                    },
                    [&](qreal u) {
                        return Ink{blended(skin, fire, softly(at * 0.8, at + 0.18, u)),
                                   0.96 * (1.0 - 0.8 * softly(0.70, 1.0, u))};
                    });
            }
            continue;
        }

        // Each of the others comes apart into three where the tail begins.
        const qreal e = g / 0.70;
        for (int z = -1; z <= 1; ++z) {
            const qreal which = held(e + z * 0.030, -1.0, 1.0);
            const qreal reach = 0.98 - 0.12 * which * which + 0.16 * (drawn(i * 5 + z * 11 + 40) - 0.5);
            const qreal at = 0.985 / (0.985 + reach);
            const Tint fire = blended(in.fins, in.tips, drawn(i * 9 + z));
            const Frond line = ray(back, which, reach);
            brush.stroke(
                52,
                [&](qreal u) {
                    const qreal d = u * (0.985 + reach);
                    return d < 0.985
                               ? back.at(d, mixed(g, which * 0.70, softly(0.7, 0.985, d)) * girth(d))
                               : line.at((d - 0.985) / reach);
                },
                [&](qreal u) {
                    if (z != 0 && u < at * 0.80) {
                        return 0.0;
                    }
                    return thick *
                           (u < at ? mixed(0.0020, 0.0044, std::sin(kPi * std::pow(u / at, 0.55))) + 0.0008
                                   : mixed(0.0030, 0.0012, (u - at) / (1.0 - at)) * (0.75 + 0.6 * q));
                },
                [&](qreal u) {
                    return Ink{blended(skin, fire, softly(at * 0.78, at * 1.18, u)),
                               0.96 * (1.0 - 0.75 * softly(0.74, 1.0, u))};
                });
        }
    }
}

}  // namespace

FishItem::FishItem(QQuickItem* parent) : QQuickItem(parent) {
    setFlag(ItemHasContents, true);
}

// --- the light on it --------------------------------------------------------------

void FishItem::readLamps() {
    m_lamps.clear();
    const qsizetype many = std::min(m_lampsTold.size(), m_lightsTold.size());
    for (qsizetype i = 0; i < many; ++i) {
        const auto lamp = m_lampsTold.at(i).value<QVector4D>();
        m_lamps.push_back({lamp.x(), lamp.y(), std::max(1.0F, lamp.z()), lamp.w(),
                           asLight(m_lightsTold.at(i).value<QColor>())});
    }
}

void FishItem::readWallpaper() {
    // Whatever is still being read is for what it was before.
    const int asked = ++m_wallpaperAsked;
    if (!m_lampsTold.isEmpty() || m_screenSize.isEmpty()) {
        return;
    }

    // Read small, since it is only for its light, and still not where a frame
    // would wait for it. The last one stays until the new one is there.
    const QPointer<FishItem> item(this);
    const QString path = m_wallpaper.isLocalFile() ? m_wallpaper.toLocalFile() : QString{};
    const QColor ground = m_wallpaperGround;
    const QSize screen = m_screenSize.scaled(kAcross * 4, kAcross * 4, Qt::KeepAspectRatioByExpanding);
    if (path.isEmpty() && ground.alpha() == 0) {
        m_field.clear();
        update();
        return;
    }

    QThreadPool::globalInstance()->start([item, asked, path, ground, screen] {
        const QImage laid = wallpaperAsItLies(path, ground, screen)
                                .scaled(kAcross, kDown, Qt::IgnoreAspectRatio, Qt::SmoothTransformation)
                                .convertToFormat(QImage::Format_RGB32);

        // As light adds up, the right way up again, and each place with what is
        // around it, so that it changes softly from one to the next.
        std::vector<Tint> sharp(static_cast<std::size_t>(kAcross) * kDown);
        for (int y = 0; y < kDown; ++y) {
            for (int x = 0; x < kAcross; ++x) {
                sharp[static_cast<std::size_t>(y * kAcross + x)] = asLight(laid.pixelColor(x, kDown - 1 - y));
            }
        }
        std::vector<Tint> soft(sharp.size());
        for (int y = 0; y < kDown; ++y) {
            for (int x = 0; x < kAcross; ++x) {
                Tint sum;
                float weight = 0.0F;
                for (int j = -4; j <= 4; ++j) {
                    for (int i = -4; i <= 4; ++i) {
                        const float much = std::exp(-static_cast<float>(i * i + j * j) / 9.0F);
                        const int from = std::clamp(y + j, 0, kDown - 1) * kAcross + std::clamp(x + i, 0, kAcross - 1);
                        const Tint& one = sharp[static_cast<std::size_t>(from)];
                        sum.red += one.red * much;
                        sum.green += one.green * much;
                        sum.blue += one.blue * much;
                        weight += much;
                    }
                }
                soft[static_cast<std::size_t>(y * kAcross + x)] = {sum.red / weight, sum.green / weight,
                                                                   sum.blue / weight};
            }
        }

        QMetaObject::invokeMethod(
            QCoreApplication::instance(),
            [item, asked, soft] {
                if (item.isNull() || item->m_wallpaperAsked != asked) {
                    return;
                }
                item->m_field = soft;
                item->update();
            },
            Qt::QueuedConnection);
    });
}

Tint FishItem::around(qreal x, qreal y) const {
    if (!m_lamps.empty()) {
        const Tint dark = asLight(m_dark);
        std::array<qreal, 3> sum = {dark.red, dark.green, dark.blue};
        for (const Lamp& lamp : m_lamps) {
            const qreal dx = (x - lamp.x) / lamp.reach;
            const qreal dy = (y - lamp.y) / lamp.reach;
            const qreal far = dx * dx + dy * dy;
            const qreal much = lamp.strength * (0.75 * std::exp(-far * 1.6) + 0.25 / (1.0 + 5.0 * far));
            sum[0] += lamp.colour.red * much;
            sum[1] += lamp.colour.green * much;
            sum[2] += lamp.colour.blue * much;
        }
        return {static_cast<float>(sum[0]), static_cast<float>(sum[1]), static_cast<float>(sum[2])};
    }

    // Nothing to be lit by: a plain day, in which it has the colours it was given.
    if (m_field.empty() || width() <= 0.0 || height() <= 0.0) {
        return {0.15F, 0.15F, 0.15F};
    }
    const qreal u = held(x / width()) * (kAcross - 1);
    const qreal v = held(y / height()) * (kDown - 1);
    const int i = std::min(kAcross - 2, static_cast<int>(u));
    const int j = std::min(kDown - 2, static_cast<int>(v));
    const auto of = [this](int a, int b) { return m_field[static_cast<std::size_t>(b * kAcross + a)]; };
    return blended(blended(of(i, j), of(i + 1, j), u - i), blended(of(i, j + 1), of(i + 1, j + 1), u - i), v - j);
}

// Its own colour in that light, and some of the light itself, so that no light
// leaves it black.
Tint FishItem::lit(const Tint& own, const Tint& light) const {
    const qreal most = std::max({light.red, light.green, light.blue});
    const qreal colourful = 0.68 * softly(0.0, 0.10, most);
    const qreal strong = mixed(0.50, 1.60, softly(0.0, 0.75, std::sqrt(most)));
    const qreal added = 0.10 * (own.red * 0.3 + own.green * 0.5 + own.blue * 0.2);
    const auto seen = [&](float colour, float part) {
        const qreal key = mixed(1.0, part / std::max(most, 0.01), colourful) * strong;
        const qreal value = (colour * key + added * part) * m_bright;
        return std::max(0.0, value / (1.0 + 0.12 * value));
    };
    const qreal red = seen(own.red, light.red);
    const qreal green = seen(own.green, light.green);
    const qreal blue = seen(own.blue, light.blue);
    // In the brightest light it is as bright as a display goes, and still that colour.
    const qreal over = std::max({1.0, red, green, blue});
    const auto shown = [over](qreal value) { return static_cast<float>(std::pow(value / over, 1.0 / 2.2)); };
    return {shown(red), shown(green), shown(blue)};
}

// --- drawing -----------------------------------------------------------------------

QPointF FishItem::placeAt(qreal time) const {
    const Spot at = Way{m_roam.width(), m_roam.height(), m_pace, m_upright}.at(time);
    return {m_middle.x() + at.x, m_middle.y() - at.y};
}

QColor FishItem::lightAt(const QPointF& place) const {
    const Tint light = around(place.x(), place.y());
    return QColor::fromRgbF(std::min(1.0F, light.red), std::min(1.0F, light.green), std::min(1.0F, light.blue));
}

bool FishItem::hasWallpaper() const {
    return !m_field.empty();
}

QSGNode* FishItem::updatePaintNode(QSGNode* node, UpdatePaintNodeData* /*data*/) {
    m_shapes.start(m_pixel);
    if (width() > 1.0 && height() > 1.0 && m_length > 1.0) {
        const Back back =
            backAt(m_time, Way{m_roam.width(), m_roam.height(), m_pace, m_upright}, m_length);
        const Shades shades = shadesOf(m_body, m_fins, m_tips);
        Brush brush([this](std::vector<Rib>& ribs) {
            for (Rib& rib : ribs) {
                rib.at = {m_middle.x() + rib.at.x, m_middle.y() - rib.at.y};
                rib.colour = lit(rib.colour, around(rib.at.x, rib.at.y));
            }
            m_shapes.band(ribs);
        });
        if (m_look == QLatin1String("paper")) {
            paper(brush, back, shades);
            m_shapes.castShadow({m_length * 0.019, m_length * 0.035}, 0.30);
        } else if (m_look == QLatin1String("threads")) {
            threads(brush, back, shades);
        } else {
            leaves(brush, back, shades);
        }
    }
    return m_shapes.into(node);
}

// --- what it is told ----------------------------------------------------------------

#define LW_FISH_PROPERTY(Type, Name, Setter, Member, Signal)                                                \
    Type FishItem::Name() const {                                                                           \
        return Member;                                                                                      \
    }                                                                                                       \
    void FishItem::Setter(Type value) {                                                                     \
        if (Member == value) {                                                                              \
            return;                                                                                         \
        }                                                                                                   \
        Member = value;                                                                                     \
        emit Signal();                                                                                      \
        update();                                                                                           \
    }

LW_FISH_PROPERTY(qreal, time, setTime, m_time, timeChanged)
LW_FISH_PROPERTY(qreal, length, setLength, m_length, wayChanged)
LW_FISH_PROPERTY(qreal, pace, setPace, m_pace, wayChanged)
LW_FISH_PROPERTY(bool, upright, setUpright, m_upright, wayChanged)
LW_FISH_PROPERTY(qreal, bright, setBright, m_bright, lookChanged)
LW_FISH_PROPERTY(qreal, pixel, setPixel, m_pixel, lookChanged)

#undef LW_FISH_PROPERTY

QString FishItem::look() const {
    return m_look;
}

void FishItem::setLook(const QString& look) {
    if (m_look == look) {
        return;
    }
    m_look = look;
    emit lookChanged();
    update();
}

QPointF FishItem::middle() const {
    return m_middle;
}

void FishItem::setMiddle(const QPointF& middle) {
    if (m_middle == middle) {
        return;
    }
    m_middle = middle;
    emit wayChanged();
    update();
}

QSizeF FishItem::roam() const {
    return m_roam;
}

void FishItem::setRoam(const QSizeF& roam) {
    if (m_roam == roam) {
        return;
    }
    m_roam = roam;
    emit wayChanged();
    update();
}

QColor FishItem::body() const {
    return m_body;
}

void FishItem::setBody(const QColor& body) {
    if (m_body == body) {
        return;
    }
    m_body = body;
    emit lookChanged();
    update();
}

QColor FishItem::fins() const {
    return m_fins;
}

void FishItem::setFins(const QColor& fins) {
    if (m_fins == fins) {
        return;
    }
    m_fins = fins;
    emit lookChanged();
    update();
}

QColor FishItem::tips() const {
    return m_tips;
}

void FishItem::setTips(const QColor& tips) {
    if (m_tips == tips) {
        return;
    }
    m_tips = tips;
    emit lookChanged();
    update();
}

QVariantList FishItem::lamps() const {
    return m_lampsTold;
}

void FishItem::setLamps(const QVariantList& lamps) {
    m_lampsTold = lamps;
    readLamps();
    emit lightChanged();
    update();
}

QVariantList FishItem::lights() const {
    return m_lightsTold;
}

void FishItem::setLights(const QVariantList& lights) {
    m_lightsTold = lights;
    readLamps();
    emit lightChanged();
    update();
}

QColor FishItem::dark() const {
    return m_dark;
}

void FishItem::setDark(const QColor& dark) {
    if (m_dark == dark) {
        return;
    }
    m_dark = dark;
    emit lightChanged();
    update();
}

QUrl FishItem::wallpaper() const {
    return m_wallpaper;
}

void FishItem::setWallpaper(const QUrl& wallpaper) {
    if (m_wallpaper == wallpaper) {
        return;
    }
    m_wallpaper = wallpaper;
    readWallpaper();
    emit wallpaperChanged();
}

QColor FishItem::wallpaperGround() const {
    return m_wallpaperGround;
}

void FishItem::setWallpaperGround(const QColor& ground) {
    if (m_wallpaperGround == ground) {
        return;
    }
    m_wallpaperGround = ground;
    readWallpaper();
    emit wallpaperChanged();
}

QSize FishItem::screenSize() const {
    return m_screenSize;
}

void FishItem::setScreenSize(const QSize& size) {
    if (m_screenSize == size) {
        return;
    }
    m_screenSize = size;
    readWallpaper();
    emit wallpaperChanged();
}

}  // namespace lw::view
