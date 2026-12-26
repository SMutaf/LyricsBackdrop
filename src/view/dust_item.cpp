#include "view/dust_item.h"

#include <algorithm>
#include <cmath>

namespace lw::view {
namespace {

// How long each of them is there before it starts from the mouth again.
constexpr qreal kLasts = 4.2;

// How far from the display it is all seen from, in halves of its height.
constexpr qreal kEye = 4.6;

struct Place {
    qreal x = 0.0;
    qreal y = 0.0;
    qreal z = 0.0;
};

// As if drawn from a hat, and always the same for the same speck.
[[nodiscard]] qreal drawn(qreal n) {
    const qreal value = std::sin(n * 91.345 + 7.1) * 47453.5453;
    return value - std::floor(value);
}

[[nodiscard]] qreal smoothly(qreal from, qreal to, qreal value) {
    const qreal k = std::clamp((value - from) / (to - from), 0.0, 1.0);
    return k * k * (3.0 - 2.0 * k);
}

// Which time round a speck is on, and how long it has been out.
struct Flight {
    qreal which = 0.0;
    qreal age = 0.0;
    bool again = false;
};

[[nodiscard]] Flight flightOf(int speck, qreal time) {
    Flight flight{static_cast<qreal>(speck), 0.0, false};
    flight.age = time - drawn(flight.which) * drawn(flight.which + 0.5) * 2.3;
    if (flight.age > kLasts) {
        const qreal round = std::floor(flight.age / kLasts);
        flight.age -= round * kLasts;
        flight.which += round * 531.0;
        flight.again = true;
    }
    return flight;
}

// Where it is then, from the middle of the display, with up as more.
[[nodiscard]] Place placeOf(const Flight& flight, qreal wide) {
    constexpr Place kWay{0.866471, 0.489532, 0.097906};
    constexpr Place kAside{0.491895, -0.870654, 0.0};
    constexpr Place kAcross{-0.085243, -0.048160, 0.995196};

    const qreal round = 6.283185307 * drawn(flight.which + 0.1);
    const qreal off = 0.46 * std::sqrt(drawn(flight.which + 0.2));
    const qreal quick = 1.9 + 3.7 * std::pow(drawn(flight.which + 0.3), 1.8);
    const qreal far = quick / 1.15 * (1.0 - std::exp(-1.15 * flight.age));
    const qreal a = std::cos(round) * off;
    const qreal b = std::sin(round) * off;
    const Place way{kWay.x + kAside.x * a + kAcross.x * b, kWay.y + kAside.y * a + kAcross.y * b,
                    kWay.z + kAside.z * a + kAcross.z * b};
    const qreal over = far / std::sqrt(way.x * way.x + way.y * way.y + way.z * way.z);
    const qreal drift = 0.03 * flight.age;
    return {-wide - 0.62 + way.x * over + drift * std::sin(flight.age * 2.0 + flight.which),
            -1.36 + way.y * over - 0.045 * flight.age * flight.age +
                drift * std::cos(flight.age * 1.7 + flight.which * 2.0),
            -0.15 + way.z * over};
}

}  // namespace

DustItem::DustItem(QQuickItem* parent) : QQuickItem(parent) {
    setFlag(ItemHasContents, true);
}

QSGNode* DustItem::updatePaintNode(QSGNode* node, UpdatePaintNodeData* /*data*/) {
    m_shapes.start(m_pixel);
    const qreal half = height() / 2.0;
    if (half <= 1.0 || width() <= 1.0 || m_time <= 0.01) {
        return m_shapes.into(node);
    }

    const qreal wide = width() / height();
    const Tint colour{m_color.redF(), m_color.greenF(), m_color.blueF()};
    for (int speck = 0; speck < kSpecks; ++speck) {
        const Flight now = flightOf(speck, m_time);
        if (now.age <= 0.0) {
            continue;
        }
        // Where it was a moment ago, on this same flight.
        Flight before = now;
        before.age = std::clamp(now.age - m_rate * 0.020, 0.0, kLasts);

        const Place to = placeOf(now, wide);
        const Place from = placeOf(before, wide);
        if (to.z > kEye - 0.4 || from.z > kEye - 0.4) {
            continue;
        }
        const qreal near = kEye / (kEye - to.z) * m_zoom;
        const qreal was = kEye / (kEye - from.z) * m_zoom;
        const FlatShapes::Spot head{width() / 2.0 + to.x * near * half, half - to.y * near * half};
        const FlatShapes::Spot tail{width() / 2.0 + from.x * was * half, half - from.y * was * half};

        const qreal long_ = std::hypot(head.x - tail.x, head.y - tail.y);
        const qreal size = (0.0011 + 0.0031 * std::pow(drawn(now.which + 0.7), 4.0)) * near * half + 0.7 * m_pixel;
        const FlatShapes::Spot way = long_ > 0.01
                                         ? FlatShapes::Spot{(head.x - tail.x) / long_, (head.y - tail.y) / long_}
                                         : FlatShapes::Spot{1.0, 0.0};
        const FlatShapes::Spot middle{(head.x + tail.x) / 2.0, (head.y + tail.y) / 2.0};
        if (middle.x < -long_ || middle.x > width() + long_ || middle.y < -long_ || middle.y > height() + long_) {
            continue;
        }

        const qreal old = smoothly(kLasts, 3.0, now.age) * (now.again ? smoothly(0.0, 0.5, now.age) : 1.0);
        const qreal seen = std::min(1.0, 2.6 * size / (long_ + 2.0 * size)) *
                           (0.35 + 0.65 * drawn(now.which + 0.8)) * old;
        if (seen > 0.01) {
            m_shapes.speck(middle, way, long_ / 2.0 + size * 1.25, size * 1.25, colour, seen);
        }
    }
    return m_shapes.into(node);
}

qreal DustItem::time() const {
    return m_time;
}

void DustItem::setTime(qreal time) {
    if (m_time == time) {
        return;
    }
    m_time = time;
    emit changed();
    update();
}

qreal DustItem::rate() const {
    return m_rate;
}

void DustItem::setRate(qreal rate) {
    if (m_rate == rate) {
        return;
    }
    m_rate = rate;
    emit changed();
    update();
}

qreal DustItem::zoom() const {
    return m_zoom;
}

void DustItem::setZoom(qreal zoom) {
    if (m_zoom == zoom) {
        return;
    }
    m_zoom = zoom;
    emit changed();
    update();
}

QColor DustItem::color() const {
    return m_color;
}

void DustItem::setColor(const QColor& color) {
    if (m_color == color) {
        return;
    }
    m_color = color;
    emit changed();
    update();
}

qreal DustItem::pixel() const {
    return m_pixel;
}

void DustItem::setPixel(qreal pixel) {
    if (m_pixel == pixel) {
        return;
    }
    m_pixel = pixel;
    emit changed();
    update();
}

}  // namespace lw::view
