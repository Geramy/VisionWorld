#pragma once

#include <VWShared/Land/Action.hpp>

#include <cstdint>
#include <initializer_list>

namespace vw::land {

class ActionSet {
public:
    constexpr ActionSet() = default;
    constexpr ActionSet(std::initializer_list<Action> actions) {
        for (const auto action : actions) {
            bits_ = static_cast<std::uint8_t>(bits_ | bit(action));
        }
    }

    [[nodiscard]] static constexpr ActionSet all() { return from_bits(kAll); }
    /// Bits that stand for no action are left out.
    [[nodiscard]] static constexpr ActionSet from_bits(std::uint8_t bits) {
        ActionSet set;
        set.bits_ = bits & kAll;
        return set;
    }

    [[nodiscard]] constexpr std::uint8_t bits() const { return bits_; }
    [[nodiscard]] constexpr bool empty() const { return bits_ == 0; }
    [[nodiscard]] constexpr bool contains(Action action) const { return (bits_ & bit(action)) != 0; }
    [[nodiscard]] constexpr bool includes(ActionSet other) const {
        return (other.bits_ & ~bits_) == 0;
    }
    [[nodiscard]] constexpr ActionSet operator&(ActionSet other) const {
        return from_bits(bits_ & other.bits_);
    }
    [[nodiscard]] constexpr ActionSet operator|(ActionSet other) const {
        return from_bits(static_cast<std::uint8_t>(bits_ | other.bits_));
    }
    [[nodiscard]] constexpr bool operator==(const ActionSet&) const = default;

private:
    [[nodiscard]] static constexpr std::uint8_t bit(Action action) {
        return static_cast<std::uint8_t>(1U << static_cast<unsigned>(action));
    }

    static constexpr std::uint8_t kAll = (1U << (static_cast<unsigned>(Action::Manage) + 1U)) - 1U;

    std::uint8_t bits_ = 0;
};

}  // namespace vw::land
