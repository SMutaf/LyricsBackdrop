#include "view/statue.h"

#include <algorithm>
#include <cmath>
#include <numbers>

namespace lw::view {
namespace {

using Place = Statue::Place;

constexpr double kPi = std::numbers::pi;
constexpr double kRound = 2.0 * kPi;

[[nodiscard]] double held(double value, double least = 0.0, double most = 1.0) {
    return std::clamp(value, least, most);
}

[[nodiscard]] double mixed(double from, double to, double share) {
    return from + (to - from) * share;
}

[[nodiscard]] Place mixed(const Place& from, const Place& to, double share) {
    return {mixed(from.x, to.x, share), mixed(from.y, to.y, share), mixed(from.z, to.z, share)};
}

[[nodiscard]] double softly(double from, double to, double value) {
    const double k = held((value - from) / (to - from));
    return k * k * (3.0 - 2.0 * k);
}

// As if drawn from a hat, and always the same for the same question.
[[nodiscard]] double drawn(double n) {
    const double value = std::sin(n * 127.1 + 11.7) * 43758.5453;
    return value - std::floor(value);
}

[[nodiscard]] double hill(double off, double wide) {
    return std::exp(-off * off / (wide * wide));
}

// The same way round, but by the shorter way.
[[nodiscard]] double around(double angle) {
    return angle - kRound * std::floor(angle / kRound + 0.5);
}

[[nodiscard]] double lengthOf(const Place& way) {
    return std::hypot(way.x, way.y, way.z);
}

[[nodiscard]] Place straight(const Place& way) {
    const double much = lengthOf(way);
    return much > 0.0 ? Place{way.x / much, way.y / much, way.z / much} : Place{1.0, 0.0, 0.0};
}

// --- the body ----------------------------------------------------------------------------

// How she stands at a height: half as wide and half as deep as she is there, and where the
// middle of her is.
struct Girth {
    double height = 0.0;
    double wide = 0.0;
    double deep = 0.0;
    double x = 0.0;
    double z = 0.0;
};

constexpr std::array<Girth, 15> kBody = {{{0.000, 0.128, 0.120, 0.030, 0.000},
                                          {0.100, 0.092, 0.092, 0.018, 0.004},
                                          {0.220, 0.078, 0.080, 0.004, 0.010},
                                          {0.340, 0.090, 0.086, -0.014, 0.012},
                                          {0.460, 0.108, 0.092, -0.034, 0.004},
                                          {0.540, 0.113, 0.090, -0.042, -0.004},
                                          {0.610, 0.095, 0.074, -0.032, 0.000},
                                          {0.675, 0.070, 0.057, -0.012, 0.006},
                                          {0.740, 0.078, 0.063, 0.004, 0.008},
                                          {0.810, 0.093, 0.069, 0.012, 0.004},
                                          {0.870, 0.104, 0.060, 0.012, -0.004},
                                          {0.905, 0.092, 0.047, 0.011, -0.010},
                                          {0.930, 0.056, 0.038, 0.011, -0.010},
                                          {0.955, 0.034, 0.033, 0.012, -0.006},
                                          {1.000, 0.030, 0.031, 0.018, 0.004}}};

// Between those it is a smooth curve through them, and a little beyond either end too.
[[nodiscard]] Girth girthAt(double height) {
    std::size_t i = 0;
    while (i < kBody.size() - 2 && kBody[i + 1].height < height) {
        ++i;
    }
    const Girth& p = kBody[i];
    const Girth& q = kBody[i + 1];
    const Girth& before = kBody[i > 0 ? i - 1 : 0];
    const Girth& after = kBody[std::min(kBody.size() - 1, i + 2)];
    const double span = q.height - p.height;
    const double f = held((height - p.height) / span, -0.4, 1.4);
    const double f2 = f * f;
    const double f3 = f2 * f;

    const auto along = [&](double Girth::*part) {
        const double in = (q.*part - before.*part) / (q.height - before.height);
        const double out = (after.*part - p.*part) / (after.height - p.height);
        return (2.0 * f3 - 3.0 * f2 + 1.0) * p.*part + (f3 - 2.0 * f2 + f) * span * in +
               (3.0 * f2 - 2.0 * f3) * q.*part + (f3 - f2) * span * out;
    };
    return {height, along(&Girth::wide), along(&Girth::deep), along(&Girth::x), along(&Girth::z)};
}

// The place on her at a height, so far round from her front, and that much beyond her skin.
[[nodiscard]] Place skin(double angle, double height, double off = 0.0) {
    const Girth girth = girthAt(height);
    const double s = std::sin(angle);
    const double c = std::cos(angle);

    // The breast under the cloth, the seat, and the knee of the leg that bears no weight.
    double full = 1.0;
    full += 0.30 * hill(height - 0.805, 0.045) * (hill(around(angle - 0.56), 0.42) + hill(around(angle + 0.56), 0.42));
    full += 0.16 * hill(height - 0.53, 0.07) * hill(around(angle - kPi), 0.9);
    full += 0.34 * hill(height - 0.29, 0.11) * hill(around(angle - 0.55), 0.50);
    full -= 0.10 * hill(height - 0.24, 0.16) * hill(around(angle + 0.12), 0.30);

    // Her hips lean one way and her shoulders the other.
    const double lean = mixed(0.16, -0.20, softly(0.52, 0.90, height));
    const double x = girth.x + s * (girth.wide * full + off);
    const double z = girth.z + c * (girth.deep * full + off);
    return {x, height + x * lean * softly(0.2, 0.5, height), z};
}

// Away from the middle of her there.
[[nodiscard]] Place outwards(const Place& place, double height) {
    const Girth girth = girthAt(height);
    return straight({place.x - girth.x, 0.0, place.z - girth.z});
}

// Where the neck is broken off, at a slant.
[[nodiscard]] double breakOf(double angle) {
    return 0.984 + 0.0085 * std::sin(angle) - 0.013 * std::cos(angle);
}

// What is left of an arm, broken off above the elbow, from the shoulder to there.
struct Arm {
    Place from;
    Place to;

    [[nodiscard]] Place way() const {
        return {to.x - from.x, to.y - from.y, to.z - from.z};
    }
};

[[nodiscard]] const Arm& armOn(int side) {
    static const Arm left{{-0.082, 0.872, -0.006}, {-0.138, 0.742, 0.020}};
    static const Arm right{{0.106, 0.874, -0.006}, {0.186, 0.800, -0.030}};
    return side < 0 ? left : right;
}

// Which way its skin faces, so far round it.
[[nodiscard]] Place armFaces(int side, double angle) {
    const Place way = straight(armOn(side).way());
    return {-way.y * std::sin(angle), way.x * std::sin(angle), std::cos(angle)};
}

// The place on it so far along, which starts within the shoulder, and so far round.
[[nodiscard]] Place onArm(int side, double angle, double along) {
    const Arm& arm = armOn(side);
    const double shoulder = along < 0.0 ? std::sqrt(std::max(0.0, 1.0 - std::pow(along / 0.30, 2.0))) : 1.0;
    const double thick = mixed(0.039, 0.027, softly(0.0, 1.0, along)) * shoulder;
    Place middle = mixed(arm.from, arm.to, along);
    middle.y -= 0.20 * middle.x;
    const Place facing = armFaces(side, angle);
    return {middle.x + facing.x * thick, middle.y + facing.y * thick, middle.z + facing.z * thick};
}

// --- the lines the leaves lie along ----------------------------------------------------------

struct On {
    double angle = 0.0;
    double height = 0.0;
};

// How far a line bows to the side on its way, how far off her skin it begins and ends, and
// how much more in between.
struct Bow {
    double bow = 0.0;
    double from = 0.0;
    double to = 0.0;
    double lift = 0.0;
};

[[nodiscard]] std::function<Place(double)> arc(const On& from, const On& to, const Bow& bow) {
    return [from, to, bow](double v) {
        const double k = std::sin(kPi * v);
        return skin(mixed(from.angle, to.angle, v) + bow.bow * k,
                    mixed(from.height, to.height, v),
                    mixed(bow.from, bow.to, v * v) + bow.lift * k);
    };
}

// The hip she stands on, which holds the cloth.
constexpr On kHip{-1.25, 0.575};

// A leaf lies on her, and being flat it cuts a little into what is round: so much nearer
// than it is, it is not hidden by what it lies on.
constexpr double kLaidOn = 0.012;
constexpr double kLaidOnBreak = 0.003;

// An edge that is never softened, for what has none.
constexpr float kNoEdge = 99.0F;

}  // namespace

Place Statue::View::of(const Place& place) const {
    const double high = place.y - kMiddle;
    const double up = high * kDownCosine - place.z * kDownSine;
    const double near = high * kDownSine + place.z * kDownCosine;
    const double large = kFar / (kFar - near) * unit;
    return {middle.x() + place.x * large, middle.y() - up * large, near};
}

Statue::Statue() {
    drape();
    bare();

    sheet(
        48, 56,
        [](double angle, double v) {
            return skin(angle, mixed(0.08, breakOf(angle), v), mixed(-0.004, 0.0, softly(0.85, 1.0, v)));
        },
        [](double angle, double v) {
            const double height = mixed(0.08, 0.985, v);
            return outwards(skin(angle, height), height);
        });
    for (const int side : {-1, 1}) {
        sheet(
            32, 12, [side](double angle, double v) { return onArm(side, angle, -0.28 + 1.265 * v); },
            [side](double angle, double /*v*/) { return armFaces(side, angle); });
    }
}

const std::vector<quint32>& Statue::body() const {
    return m_body;
}

int Statue::leafCount() const {
    return static_cast<int>(m_leaves.size());
}

// --- her leaves --------------------------------------------------------------------------------

void Statue::leaf(const Way& way, double wide, double widest, double tone, const Kind& kind) {
    Leaf made;
    made.tone = tone;
    made.alpha = kind.alpha;
    made.loose = kind.loose;
    made.under = kind.under;
    made.seed = static_cast<double>(m_leaves.size()) * 1.7;

    // Pointed at both ends, and widest where it was asked to be.
    const double early = std::log(0.5) / std::log(widest);
    for (std::size_t i = 0; i < kPlaces; ++i) {
        const double v = static_cast<double>(i) / kSteps;
        made.line[i] = way(v);
        made.faces[i] = outwards(made.line[i], held(made.line[i].y));
        made.half[i] = wide * std::pow(std::max(0.0, std::sin(kPi * std::pow(v, early))), 0.82);
    }
    m_leaves.push_back(made);
}

void Statue::armLeaf(int side, double round, double tone) {
    leaf([side, round](double v) { return onArm(side, round, -0.24 + 1.20 * v); }, 0.019, 0.50, tone,
         {.alpha = 0.84});
    m_leaves.back().faces.fill(armFaces(side, round));
}

void Statue::breakAt(const Way& way, double wide, double tone, const Place& facing) {
    leaf(way, wide, 0.5, tone, {.alpha = 1.0});
    Leaf& made = m_leaves.back();
    made.broken = true;
    made.faces.fill(straight(facing));
    for (std::size_t i = 0; i < kPlaces; ++i) {
        const double off = 2.0 * static_cast<double>(i) / kSteps - 1.0;
        made.half[i] = wide * std::sqrt(std::max(0.0, 1.0 - off * off));
    }
}

// Leaves that all start at the hip and open down and across her, over the knee: as wide at
// their ends as they are tight where they are held.
void Statue::fan(int many,
                 double from,
                 double to,
                 double low,
                 double high,
                 double wide,
                 const std::vector<double>& tones,
                 double off) {
    for (int i = 0; i < many; ++i) {
        const double k = static_cast<double>(i) / (many - 1);
        const double q = drawn(i * 5 + many);
        leaf(arc({kHip.angle + 0.25 * (k - 0.5), kHip.height - 0.05 * (1.0 - k) + 0.02 * k},
                 {mixed(from, to, k), mixed(low, high, k * k) + 0.02 * q},
                 {.bow = 0.42 * (k - 0.25), .from = 0.004, .to = (off + 0.02 * q) * (1.0 - 0.8 * k), .lift = 0.012 - 0.007 * k}),
             wide * (0.86 + 0.3 * q), 0.64, tones[static_cast<std::size_t>(i) % tones.size()],
             {.loose = 0.8 * (1.0 - 0.6 * k)});
    }
}

// The cloth about her hips.
void Statue::drape() {
    const auto share = [](int i, int many) { return static_cast<double>(i) / (many - 1); };
    const auto from = [](const auto& tones, int i) { return tones[static_cast<std::size_t>(i)]; };

    // Under everything, dark, where the body ends.
    for (int i = 0; i < 12; ++i) {
        const double angle = i / 12.0 * kRound;
        leaf(arc({angle, 0.30}, {angle + 0.15, -0.02 + 0.03 * drawn(i)}, {.from = -0.004, .to = 0.004}),
             0.040, 0.60, 0.09, {.alpha = 0.96, .under = true});
    }

    fan(12, -1.75, 1.95, -0.01, 0.46, 0.036,
        {0.10, 0.44, 0.22, 0.60, 0.14, 0.36, 0.70, 0.18, 0.50, 0.24, 0.40, 0.14}, 0.012);
    fan(7, -1.30, 1.10, 0.05, 0.20, 0.022, {0.56, 0.16, 0.38, 0.08, 0.66, 0.24, 0.46}, 0.020);

    // The end of it, let hang free at her side.
    constexpr std::array kHanging = {0.16, 0.54, 0.30, 0.66, 0.12, 0.40};
    for (int i = 0; i < 6; ++i) {
        const double k = share(i, 6);
        const double q = drawn(i + 60);
        leaf(
            [k, q](double v) {
                Place place = skin(-1.62 - 0.25 * k, mixed(0.585, 0.20 - 0.10 * q - 0.09 * k, v),
                                   0.010 + 0.052 * std::sin(kPi * std::pow(v, 0.8) * 0.82) + 0.020 * k * v);
                place.z -= 0.035 * k * v;
                return place;
            },
            0.020 + 0.005 * q, 0.68, from(kHanging, i), {.alpha = 0.78, .loose = 2.2});
    }

    // The same round the back of her.
    constexpr std::array kBehind = {0.12, 0.42, 0.20, 0.56, 0.12, 0.34, 0.62, 0.18, 0.46};
    for (int i = 0; i < 9; ++i) {
        const double k = share(i, 9);
        leaf(arc({-1.45 - 0.2 * k, 0.585 - 0.03 * k},
                 {mixed(-1.9, -4.5, k), mixed(-0.01, 0.22, k * k) + 0.02 * drawn(i * 5 + 77)},
                 {.bow = -0.4 * (k - 0.25), .from = 0.004, .to = 0.02, .lift = 0.012}),
             0.036, 0.64, from(kBehind, i), {.loose = 0.6});
    }

    // On the side that the fan does not reach, falling straight.
    constexpr std::array kShort = {0.44, 0.16, 0.34, 0.58, 0.24};
    for (int i = 0; i < 5; ++i) {
        const double k = share(i, 5);
        leaf(arc({mixed(1.15, 2.6, k), 0.585}, {mixed(0.95, 2.35, k), 0.26 + 0.08 * drawn(i + 4)},
                 {.bow = 0.10, .from = 0.003, .to = 0.012, .lift = 0.003}),
             0.027, 0.48, from(kShort, i), {.loose = 0.4});
    }
    constexpr std::array kLong = {0.30, 0.10, 0.48, 0.18, 0.38, 0.12};
    for (int i = 0; i < 6; ++i) {
        const double k = share(i, 6);
        leaf(arc({mixed(0.9, 2.5, k), 0.50 - 0.05 * drawn(i)}, {mixed(0.75, 2.3, k), 0.04 * drawn(i + 8)},
                 {.bow = 0.06, .from = 0.004, .to = 0.030, .lift = 0.004}),
             0.030, 0.66, from(kLong, i), {.loose = 1.0});
    }

    // Its edge, rolled about her hips and tucked in.
    constexpr std::array kRolled = {0.74, 0.14, 0.50, 0.26};
    for (int i = 0; i < 4; ++i) {
        const double k = share(i, 4);
        leaf(arc({kHip.angle - 0.5 + 0.2 * k, 0.600 - 0.020 * k}, {1.9 + 0.3 * k, 0.635 - 0.042 * k},
                 {.from = 0.004, .to = 0.006, .lift = 0.010 - 0.002 * k}),
             0.017, 0.40, from(kRolled, i), {.alpha = 0.88});
    }
    constexpr std::array kRolledBehind = {0.58, 0.14, 0.42, 0.22};
    for (int i = 0; i < 4; ++i) {
        const double k = share(i, 4);
        leaf(arc({1.4 + 0.2 * k, 0.640 - 0.036 * k}, {4.9, 0.610 - 0.030 * k},
                 {.from = 0.006, .to = 0.004, .lift = 0.008}),
             0.017, 0.55, from(kRolledBehind, i), {.alpha = 0.88});
    }
}

// Above it, few and long, the way the body under them runs: from the shoulders round the
// breast to the waist, and across.
void Statue::bare() {
    leaf(arc({-0.10, 0.955}, {0.10, 0.70}, {-0.12, 0.001, 0.002, 0.001}), 0.020, 0.46, 0.26, {});
    leaf(arc({kPi - 0.1, 0.955}, {kPi + 0.1, 0.63}, {0.1, 0.001, 0.002, 0.001}), 0.026, 0.46, 0.40, {});

    // From where to where and how it bows, on the right side of her; how wide and where the
    // widest; how light on the left, which the light comes from, and on the right.
    struct Laid {
        On from;
        On to;
        double bow;
        double lift;
        double wide;
        double widest;
        double left;
        double right;
        double alpha;
    };
    constexpr std::array<Laid, 10> kLaid = {
        {{{1.15, 0.905}, {-0.15, 0.665}, 0.62, 0.004, 0.030, 0.40, 0.52, 0.30, 0.80},
         {{1.45, 0.890}, {0.40, 0.640}, 0.50, 0.004, 0.028, 0.44, 0.24, 0.12, 0.82},
         {{1.75, 0.870}, {1.00, 0.625}, 0.25, 0.002, 0.026, 0.46, 0.62, 0.40, 0.80},
         {{0.95, 0.925}, {0.20, 0.735}, -0.10, 0.003, 0.019, 0.42, 0.70, 0.46, 0.76},
         {{0.30, 0.950}, {1.40, 0.885}, 0.00, 0.003, 0.015, 0.50, 0.40, 0.22, 0.82},
         {{0.12, 0.735}, {0.50, 0.600}, -0.20, 0.002, 0.019, 0.50, 0.44, 0.20, 0.78},
         {{2.15, 0.905}, {2.55, 0.640}, -0.35, 0.002, 0.034, 0.40, 0.34, 0.16, 0.80},
         {{2.75, 0.925}, {2.95, 0.650}, -0.25, 0.002, 0.026, 0.42, 0.50, 0.26, 0.80},
         {{1.35, 0.800}, {1.75, 0.600}, 0.15, 0.002, 0.022, 0.50, 0.20, 0.34, 0.80},
         {{1.90, 0.880}, {1.55, 0.690}, 0.10, 0.002, 0.018, 0.46, 0.54, 0.56, 0.78}}};
    constexpr std::array kArm = {0.50, 0.22, 0.40, 0.64, 0.30};

    for (const int side : {-1, 1}) {
        for (const Laid& laid : kLaid) {
            leaf(arc({side * laid.from.angle, laid.from.height}, {side * laid.to.angle, laid.to.height},
                     {side * laid.bow, 0.002, 0.003, laid.lift}),
                 laid.wide, laid.widest, side < 0 ? laid.left : laid.right, {.alpha = laid.alpha});
        }
        // What is left of the arms, and where they are broken.
        for (std::size_t i = 0; i < kArm.size(); ++i) {
            armLeaf(side, static_cast<double>(i) / kArm.size() * kRound + 0.5, kArm[i] - (side > 0 ? 0.03 : 0.0));
        }
        breakAt(
            [side](double v) {
                return mixed(onArm(side, kPi / 2.0, 0.985), onArm(side, -kPi / 2.0, 0.985), v);
            },
            0.0268, 0.78, armOn(side).way());
    }

    constexpr std::array kNeck = {0.50, 0.16, 0.32, 0.12, 0.40, 0.22};
    for (std::size_t i = 0; i < kNeck.size(); ++i) {
        const double angle = static_cast<double>(i) / kNeck.size() * kRound + 0.2;
        leaf(arc({angle + 0.5, 0.905}, {angle, 0.975 + 0.012 * std::sin(angle + 0.8)}, {.from = 0.003, .to = 0.001}),
             0.015, 0.56, kNeck[i], {.alpha = 0.84});
    }
    breakAt(
        [](double v) {
            return mixed(skin(-kPi / 2.0, breakOf(-kPi / 2.0)), skin(kPi / 2.0, breakOf(kPi / 2.0)), v);
        },
        0.0325, 0.80, {-0.35, 1.0, 0.42});
}

// A part of the body as squares, so many round it and so many up.
void Statue::sheet(int across,
                   int up,
                   const std::function<Place(double, double)>& at,
                   const std::function<Place(double, double)>& facing) {
    const auto first = static_cast<quint32>(m_skin.size());
    const auto row = static_cast<quint32>(across + 1);
    for (int j = 0; j <= up; ++j) {
        for (int i = 0; i <= across; ++i) {
            const double angle = static_cast<double>(i) / across * kRound;
            const double v = static_cast<double>(j) / up;
            m_skin.push_back(at(angle, v));
            m_skinFaces.push_back(facing(angle, v));
            if (i < across && j < up) {
                const quint32 k = first + static_cast<quint32>(j) * row + static_cast<quint32>(i);
                m_body.insert(m_body.end(), {k, k + 1, k + row, k + 1, k + row + 1, k + row});
            }
        }
    }
}

// --- laying her out ------------------------------------------------------------------------------

std::size_t Statue::lay(const View& view,
                        double turn,
                        double time,
                        double wind,
                        std::vector<Corner>& corners,
                        std::vector<quint32>& leaves) const {
    const double c = std::cos(turn);
    const double s = std::sin(turn);
    const auto turned = [c, s](const Place& place) {
        return Place{place.x * c + place.z * s, place.y, place.z * c - place.x * s};
    };
    // Lit from the left and a little from the front.
    const auto lit = [](const Place& facing) { return 0.30 * facing.z - 0.75 * facing.x; };

    corners.clear();
    leaves.clear();
    corners.reserve(m_skin.size() + m_leaves.size() * kPlaces * 2);
    for (std::size_t i = 0; i < m_skin.size(); ++i) {
        const Place at = view.of(turned(m_skin[i]));
        const double tone = held(0.09 + 0.10 * lit(turned(m_skinFaces[i])), 0.03, 0.90);
        corners.push_back({static_cast<float>(at.x), static_cast<float>(at.y), static_cast<float>(at.z),
                           static_cast<float>(tone), 1.0F, 0.0F, kNoEdge});
    }

    // Which stretches of each leaf are seen from their underside: how wide it is across the
    // way it runs, as it is seen, with less than nothing for that.
    std::vector<std::array<double, kPlaces>> flats(m_leaves.size());

    for (std::size_t n = 0; n < m_leaves.size(); ++n) {
        const Leaf& leaf = m_leaves[n];
        std::array<Place, kPlaces> line;
        std::array<Place, kPlaces> seen;
        for (std::size_t i = 0; i < kPlaces; ++i) {
            Place place = leaf.line[i];
            if (leaf.loose > 0.0) {
                const double v = static_cast<double>(i) / kSteps;
                const double sway = leaf.loose * v * v * (0.0045 + 0.010 * wind);
                place.x += sway * std::sin(time * 1.1 + leaf.seed - v * 2.2);
                place.z += sway * std::sin(time * 0.9 + leaf.seed * 1.9 - v * 2.0);
            }
            line[i] = turned(place);
            seen[i] = view.of(line[i]);
        }

        for (std::size_t i = 0; i < kPlaces; ++i) {
            const std::size_t back = i > 0 ? i - 1 : 0;
            const std::size_t on = std::min<std::size_t>(kPlaces - 1, i + 1);
            const Place way{line[on].x - line[back].x, line[on].y - line[back].y, line[on].z - line[back].z};
            const Place facing = turned(leaf.faces[i]);

            // Across it: along her skin, at right angles to the way it runs.
            Place aside{way.y * facing.z - way.z * facing.y, way.z * facing.x - way.x * facing.z,
                        way.x * facing.y - way.y * facing.x};
            const double much = lengthOf(aside);
            const double wide = much > 0.0 ? leaf.half[i] / much : 0.0;
            aside = {aside.x * wide, aside.y * wide, aside.z * wide};
            const Place& at = line[i];
            const Place one = view.of({at.x - aside.x, at.y - aside.y, at.z - aside.z});
            const Place two = view.of({at.x + aside.x, at.y + aside.y, at.z + aside.z});
            const double dx = (two.x - one.x) / 2.0;
            const double dy = (two.y - one.y) / 2.0;
            const double dz = (two.z - one.z) / 2.0;

            // Straight across the way it runs on the display.
            const double far = std::hypot(seen[on].x - seen[back].x, seen[on].y - seen[back].y);
            const double over = far > 0.0 ? 1.0 / far : 1.0;
            const double acrossX = -(seen[on].y - seen[back].y) * over;
            const double acrossY = (seen[on].x - seen[back].x) * over;
            const double flat = dx * acrossX + dy * acrossY;
            flats[n][i] = flat;

            // Its own two edges, and as much beyond them as softens them, which is a pixel.
            // Seen on its edge it is a hair, a pixel wide and that much fainter.
            const double half = std::max(std::abs(flat), 0.02);
            const double length = std::hypot(dx, dy);
            const bool hair = length < 0.5;
            const double more = hair ? 1.0 : std::min(2.0, length / half);
            const double edge = std::max(half, 0.5);
            const double sign = flat < 0.0 ? -1.0 : 1.0;
            const double toX = hair ? acrossX * 1.5 * sign : dx * (1.0 + more / length);
            const double toY = hair ? acrossY * 1.5 * sign : dy * (1.0 + more / length);
            const double side = edge + (hair ? 1.0 : more * half / length);

            const double light = leaf.broken ? 0.0 : (leaf.under ? 0.10 : 0.20) * lit(facing);
            const double along = leaf.broken ? 1.0 : 0.80 + 0.34 * static_cast<double>(i) / kSteps;
            const double tone = held(leaf.tone + light, 0.03, 0.90) * along;
            const double alpha = leaf.alpha * std::min(1.0, half / 0.5);
            const double x = (one.x + two.x) / 2.0;
            const double y = (one.y + two.y) / 2.0;
            const double near = (one.z + two.z) / 2.0 + (leaf.broken ? kLaidOnBreak : kLaidOn);
            for (const double e : {-1.0, 1.0}) {
                corners.push_back({static_cast<float>(x + toX * e), static_cast<float>(y + toY * e),
                                   static_cast<float>(near + dz * e), static_cast<float>(tone),
                                   static_cast<float>(alpha), static_cast<float>(side * e),
                                   static_cast<float>(edge)});
            }
        }
    }

    const auto stretches = [&](std::size_t n, bool below) {
        const auto first = static_cast<quint32>(m_skin.size() + n * kPlaces * 2);
        for (std::size_t i = 1; i < kPlaces; ++i) {
            if ((flats[n][i - 1] + flats[n][i] <= 0.0) == below) {
                const quint32 b = first + static_cast<quint32>(i) * 2;
                const quint32 a = b - 2;
                leaves.insert(leaves.end(), {a, a + 1, b, b, a + 1, b + 1});
            }
        }
    };

    // The ones seen from their underside first, and of those the outermost undermost.
    for (std::size_t n = m_leaves.size(); n-- > 0;) {
        if (!m_leaves[n].broken) {
            stretches(n, true);
        }
    }
    const std::size_t below = leaves.size();
    for (std::size_t n = 0; n < m_leaves.size(); ++n) {
        stretches(n, false);
    }
    return below;
}

}  // namespace lw::view
