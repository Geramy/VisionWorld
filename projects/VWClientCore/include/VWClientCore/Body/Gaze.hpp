#pragma once

#include <VWClientCore/Body/BodyMath.hpp>
#include <VWShared/Avatar/BodyPose.hpp>

#include <cstdint>
#include <optional>

namespace vw::client {

/// Where someone looks: at a person near them for a while, then past them, as people
/// do. The eyes get there first and the head follows most of the way.
class Gaze {
public:
    explicit Gaze(std::uint64_t person);

    struct Direction {
        /// To the person's left, and up.
        float yaw = 0.0F;
        float pitch = 0.0F;
    };

    /// `somebody` is where the eyes of someone near are, measured from this person's
    /// own eyes, in the axes of the body. Empty when nobody is there.
    void advance(const std::optional<avatar::Vector3>& somebody, float effort, float seconds);

    /// Not at anybody and nowhere else, for the next second.
    void look_ahead();

    /// For someone whose head is tracked: it already looks there, and only the eyes choose.
    void hold_head(const Direction& head) { head_ = head; }

    [[nodiscard]] const Direction& head() const { return head_; }
    /// The eyes against the head.
    [[nodiscard]] const Direction& eyes() const { return eyes_; }
    /// The eyes have just gone somewhere else.
    [[nodiscard]] bool has_jumped() const { return has_jumped_; }

    /// Sets the face shapes that move the eyes, and their lids with them.
    void write_eyes_to(avatar::BodyPose& pose) const;

private:
    void choose(bool is_somebody_near, float effort, float seconds);

    std::uint64_t person_;
    std::uint32_t count_ = 0;
    float seconds_left_ = 0.0F;
    bool is_attentive_ = true;
    Direction wander_;
    Direction head_;
    Direction eyes_;
    bool has_jumped_ = false;
};

}  // namespace vw::client
