#pragma once

#include <VWClientCore/Jump/HopDetector.hpp>
#include <VWClientCore/Jump/JumpInput.hpp>
#include <VWClientCore/Jump/SwingDetector.hpp>

#include <optional>

namespace vw::client {

/// How high neck and hands are over the floor of the player's room, empty where they
/// cannot be seen. Hands have a time of their own, because they are seen less often.
struct BodyHeights {
    double neck_seconds = 0.0;
    std::optional<float> neck;
    double hand_seconds = 0.0;
    std::optional<float> left_hand{};
    std::optional<float> right_hand{};
};

/// Reads from the player's body when they want to jump.
class JumpControls {
public:
    JumpControls(bool by_hopping, bool by_swinging) : hops_(by_hopping), swings_(by_swinging) {}

    [[nodiscard]] JumpInput read(const BodyHeights& body, bool is_pinching) {
        if (!body.neck) {
            return {};
        }
        const bool has_hopped = hops_ && hop_.watch(body.neck_seconds, *body.neck);
        const bool has_swung =
            swings_ && swing_.watch(body.hand_seconds, above(body.left_hand, *body.neck),
                                    above(body.right_hand, *body.neck), is_pinching);
        return {.jumps = has_hopped || has_swung, .own_metres_up = hop_.metres_up()};
    }

private:
    [[nodiscard]] static std::optional<float> above(const std::optional<float>& hand, float neck) {
        return hand ? std::optional{*hand - neck} : std::nullopt;
    }

    bool hops_;
    bool swings_;
    HopDetector hop_;
    SwingDetector swing_;
};

}  // namespace vw::client
