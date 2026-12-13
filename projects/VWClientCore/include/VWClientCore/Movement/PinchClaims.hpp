#pragma once

#include <VWClientCore/Movement/HeldPinches.hpp>

#include <array>
#include <cstdint>
#include <optional>
#include <string_view>

namespace vw::client {

/// Lets one part of the app have a pinch to itself. Someone who pinches the map, for
/// example, does not mean to walk.
class PinchClaims {
public:
    /// Takes in what both hands hold now.
    void update(const HeldPinches& held);

    /// From now until it ends, the pinch is no longer in unclaimed() but in claimed(). `taker`
    /// says for the log who has it, and must outlive this.
    void claim(std::uint32_t number, std::string_view taker = "something");
    /// It was meant for somebody else after all, and is in unclaimed() again.
    void give_back(std::uint32_t number);
    /// Empty while nobody has claimed it.
    [[nodiscard]] std::string_view taker_of(std::uint32_t number) const;

    [[nodiscard]] const HeldPinches& unclaimed() const { return unclaimed_; }
    [[nodiscard]] const HeldPinches& claimed() const { return claimed_; }

private:
    [[nodiscard]] bool is_claimed(const std::optional<Pinch>& pinch) const;
    void share_out();

    HeldPinches held_;
    /// One for each hand. No two pinches have the same number.
    std::array<std::uint32_t, 2> numbers_{};
    std::array<std::string_view, 2> takers_{};
    HeldPinches unclaimed_;
    HeldPinches claimed_;
};

}  // namespace vw::client
