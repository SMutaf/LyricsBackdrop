#pragma once

#include <QPointF>
#include <QtGlobal>

#include <array>
#include <cstddef>
#include <functional>
#include <vector>

namespace lw::view {

// A draped woman of antiquity whose head is gone, made of nothing but leaves that lie on
// a body nobody sees.
//
// The body is worked out in the round, so that she can be turned; what is drawn of it is
// flat. Heights go from nothing at her hem to one where the neck is broken off, and all
// else is measured in that. She faces the display, with x to its right and z towards it.
//
// The leaves always come in the same order, however she is turned, and what hides one that
// has gone round to the far side is the body under it, by its depth. Put in order by how
// near they are, a leaf would be there in one picture and gone in the next.
class Statue {
public:
    struct Place {
        double x = 0.0;
        double y = 0.0;
        double z = 0.0;
    };

    // One corner of what is drawn: where on the display and how near, how light and how
    // solid it is, and how far from the middle of its leaf and where that has its edge,
    // both in pixels.
    struct Corner {
        float x = 0.0F;
        float y = 0.0F;
        float near = 0.0F;
        float tone = 0.0F;
        float alpha = 1.0F;
        float across = 0.0F;
        float edge = 0.0F;
    };

    // How she is seen: how many pixels she is high, and where her middle is.
    struct View {
        double unit = 1.0;
        QPointF middle;

        [[nodiscard]] Place of(const Place& place) const;
    };

    // How far from her the display is, how far down one looks at her as the sine and the
    // cosine of it, and the height that is in the middle of it.
    static constexpr double kFar = 1.75;
    static constexpr double kDownSine = 0.19866933079506122;
    static constexpr double kDownCosine = 0.98006657784124163;
    static constexpr double kMiddle = 0.50;

    Statue();

    // The body and what is left of the arms, which are solid: which corners make their
    // triangles is always the same.
    [[nodiscard]] const std::vector<quint32>& body() const;

    // Lays her out, turned so far about herself, at a time in seconds and in so much wind,
    // which only her cloth feels. The corners of the body come first. The stretches of the
    // leaves that are seen from their underside do as well, and how many corners those are
    // is what it says.
    std::size_t lay(const View& view,
                    double turn,
                    double time,
                    double wind,
                    std::vector<Corner>& corners,
                    std::vector<quint32>& leaves) const;

    [[nodiscard]] int leafCount() const;

private:
    static constexpr int kSteps = 22;
    static constexpr std::size_t kPlaces = kSteps + 1;

    using Way = std::function<Place(double)>;

    // A line on her, with how wide the leaf is along it and which way it faces there.
    struct Leaf {
        std::array<Place, kPlaces> line{};
        std::array<Place, kPlaces> faces{};
        std::array<double, kPlaces> half{};
        double tone = 0.0;
        double alpha = 0.8;
        double loose = 0.0;
        double seed = 0.0;
        // Of the ones right on the body, which hardly take the light, and of the faces of
        // the breaks, which are not seen from within.
        bool under = false;
        bool broken = false;
    };

    // What there is to say of a leaf, where it is not as most of them are.
    struct Kind {
        double alpha = 0.8;
        double loose = 0.0;
        bool under = false;
    };

    void leaf(const Way& way, double wide, double widest, double tone, const Kind& kind);
    void armLeaf(int side, double round, double tone);
    void breakAt(const Way& way, double wide, double tone, const Place& facing);
    void fan(int many, double from, double to, double low, double high, double wide, const std::vector<double>& tones, double off);
    void sheet(int across,
               int up,
               const std::function<Place(double, double)>& at,
               const std::function<Place(double, double)>& facing);

    void drape();
    void bare();

    std::vector<Leaf> m_leaves;
    std::vector<Place> m_skin;
    std::vector<Place> m_skinFaces;
    std::vector<quint32> m_body;
};

}  // namespace lw::view
