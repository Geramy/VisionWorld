#pragma once

#include <VWClientCore/Body/ActedBody.hpp>
#include <VWClientCore/World/PoseSender.hpp>
#include <VWSchemas/common/Space_generated.h>

#include <cstdint>
#include <optional>
#include <string_view>

namespace vw::bot {

/// Moves the head, the arms and the fingers of a bot, and tells when others have to learn of it.
class HandActor {
public:
    static constexpr std::string_view kNames = "mixed, off, wave, talk or point";

    /// `number` sets bots apart. "mixed" does one thing after the other, and "off" shows
    /// nothing. Throws std::invalid_argument for an unknown name.
    [[nodiscard]] static HandActor named(std::string_view name, std::uint32_t number);

    /// Shows nothing.
    HandActor() = default;

    /// Moves on by one step of somebody who looks along `yaw`. Returns how far their head goes
    /// while their feet stay.
    [[nodiscard]] wire::Vec3 step(float yaw, bool is_walking, float seconds);

    /// What others have to learn now, if anything.
    [[nodiscard]] const avatar::TrackedBody* news(double now) { return sender_.next(body_, now); }

private:
    explicit HandActor(const client::ActedBody& acted) : acted_(acted) {}

    std::optional<client::ActedBody> acted_;
    std::optional<avatar::TrackedBody> body_;
    client::PoseSender sender_;
};

}  // namespace vw::bot
