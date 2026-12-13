#pragma once

#include <cstddef>
#include <cstdint>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

namespace vw::client {

/// Remembers which names are drawn in which of a few places, so each is drawn once.
/// A place is given to another name when it was not needed for longest.
class NameShelf {
public:
    /// A place that was needed in the last `frames_in_flight` frames stays, because
    /// the graphics chip may still read it.
    NameShelf(std::size_t places, std::uint32_t frames_in_flight);

    void begin_frame() { ++frame_; }

    /// Where `name` is already drawn. Counts as needed.
    [[nodiscard]] std::optional<std::size_t> find(std::string_view name);

    /// Where to draw `name`, which find() did not know. Empty when no place is free.
    [[nodiscard]] std::optional<std::size_t> put(std::string_view name);

    /// For how many places to make pictures so that `place` has one: some more than needed, as each
    /// further step copies the pictures, but never more than `most`. Places are taken in order.
    [[nodiscard]] static std::size_t room_for(std::size_t place, std::size_t most);

private:
    struct Place {
        std::string name;
        /// 0 for a place that was never used.
        std::uint64_t needed_at = 0;
    };

    std::vector<Place> places_;
    std::uint64_t frames_in_flight_;
    std::uint64_t frame_ = 0;
};

}  // namespace vw::client
