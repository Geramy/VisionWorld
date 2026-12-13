#pragma once

#include <cstdint>

namespace vw::client {

/// Looks at one figure, life-size and alone, and goes over from the whole of it to the face
/// and back without a jump. Heights are in metres from the soles.
class FigureCamera {
public:
    enum class Part : std::uint8_t { Body, Face };

    /// `top` is where the hair or hat of the figure ends.
    void advance(Part part, float top, float seconds);

    struct View {
        /// Of the eye, which looks straight ahead.
        float height;
        float distance;
        /// What is seen there, from the middle to the edge.
        float half_height;
        float half_width;
    };
    /// `aspect` is how many times wider than high the picture is.
    [[nodiscard]] View view(float aspect) const;

private:
    struct Aim {
        float height;
        float distance;
        float half_height;
        /// Less is never seen, however narrow the picture is.
        float half_width;
    };
    [[nodiscard]] static Aim aim_at(Part part, float top);

    Aim aim_{aim_at(Part::Body, 1.8F)};
    bool has_begun_ = false;
};

}  // namespace vw::client
