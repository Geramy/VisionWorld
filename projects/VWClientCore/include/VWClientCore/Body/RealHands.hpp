#pragma once

#include <VWClientCore/Body/BodyUnderHead.hpp>

#include <array>
#include <optional>

namespace vw::client {

/// Tells when the hands of the avatar cannot stand for the real ones, as the cameras have
/// lost a hand that the player most likely still sees.
class RealHands {
public:
    void advance(const BodyUnderHead::Head& head, const BodyUnderHead::Hands& hands, float seconds);

    [[nodiscard]] bool are_missed() const;

private:
    struct Hand {
        std::optional<avatar::Vector3> last_seen{};
        float missed_seconds = 0.0F;
    };
    std::array<Hand, 2> hands_{};
};

}  // namespace vw::client
