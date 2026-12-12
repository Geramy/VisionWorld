#pragma once

#include <VWShared/Avatar/BodyPose.hpp>

#include <cstdint>

namespace vw::client {

/// Closes the eyes for a moment every few seconds, for everyone at other times.
class Blinking {
public:
    explicit Blinking(std::uint64_t person);

    void advance(float seconds);
    /// A large move of the eyes often comes with a blink.
    void blink_soon();

    /// From 0, open, to 1.
    [[nodiscard]] float closed() const;
    void write_to(avatar::BodyPose& pose) const;

private:
    std::uint64_t person_;
    std::uint32_t count_ = 0;
    /// Until the next blink begins, or below 0 while there is one.
    float seconds_left_;
};

}  // namespace vw::client
