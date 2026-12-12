#pragma once

#include <VWClientCore/Body/BodyMath.hpp>

namespace vw::client {

/// How near others may come before they fade from the sight of this player. Nobody else
/// notices, so it cannot be used to push people around.
class PersonalSpace {
public:
    enum class Size { Off, Normal, Large };

    explicit constexpr PersonalSpace(Size size) : size_(size) {}

    /// From 0, gone, to 1. `metres_away` is from the eye to the middle of the body of
    /// somebody of life size.
    [[nodiscard]] constexpr float presence_at(float metres_away) const {
        const auto presence = fade_at(metres_away);
        return presence < kLeastPresence ? 0.0F : presence;
    }

private:
    /// People fade by leaving out pixels. Fewer than these look like dirt and not like somebody.
    static constexpr float kLeastPresence = 0.1F;

    [[nodiscard]] constexpr float fade_at(float metres_away) const {
        switch (size_) {
            case Size::Off:
                // Nobody wants to look at the inside of a head.
                return body::smooth(0.15F, 0.25F, metres_away);
            case Size::Large:
                return body::smooth(0.80F, 1.40F, metres_away);
            case Size::Normal:
                break;
        }
        return body::smooth(0.40F, 0.80F, metres_away);
    }

    Size size_;
};

}  // namespace vw::client
