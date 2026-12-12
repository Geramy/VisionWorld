#pragma once

#include <VWClientCore/Movement/HeldPinches.hpp>

#include <array>
#include <cstdint>
#include <optional>

namespace vw::client {

/// Lets one part of the app have a pinch to itself. Someone who pinches the map, for
/// example, does not mean to walk.
class PinchClaims {
public:
    /// Takes in what both hands hold now.
    void update(const HeldPinches& held);

    /// From now until it ends, the pinch is no longer in unclaimed() but in claimed().
    void claim(std::uint32_t number);

    [[nodiscard]] const HeldPinches& unclaimed() const { return unclaimed_; }
    [[nodiscard]] const HeldPinches& claimed() const { return claimed_; }

private:
    [[nodiscard]] bool is_claimed(const std::optional<Pinch>& pinch) const;
    void share_out();

    HeldPinches held_;
    /// One for each hand. No two pinches have the same number.
    std::array<std::uint32_t, 2> numbers_{};
    HeldPinches unclaimed_;
    HeldPinches claimed_;
};

}  // namespace vw::client
