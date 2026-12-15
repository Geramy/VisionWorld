#pragma once

#include <VWClientCore/Movement/PinchClaims.hpp>
#include <VWClientCore/Options/OptionBoard.hpp>

#include <cstddef>
#include <cstdint>
#include <optional>

namespace vw::client {

/// Reads the pinches while the options hang in the world. A pinch on a row chooses it when
/// the hand lets go. A pinch anywhere else puts the options away, and is free to walk.
class OptionPress {
public:
    struct Result {
        std::optional<std::size_t> chosen{};
        /// Non-empty while the player drags the board by its title bar, in room metres.
        std::optional<wire::Vec3> dragged{};
        bool is_beside = false;
    };

    /// Call it when the options appear. What the hands hold now does not count.
    void begin(const PinchClaims& pinches);

    /// Call it once a frame, before anyone else reads the pinches.
    [[nodiscard]] Result update(PinchClaims& pinches, const OptionBoard& board);

    /// The row that a pinch is on.
    [[nodiscard]] std::optional<std::size_t> pressed() const {
        return pinch_ && !is_dragging_ ? std::optional{row_} : std::nullopt;
    }

private:
    /// As it began (or last position while dragging).
    std::optional<Pinch> pinch_;
    std::size_t row_ = 0;
    bool is_dragging_ = false;
    /// The highest pinch number seen, as they count up.
    std::uint32_t newest_ = 0;
};

}  // namespace vw::client
