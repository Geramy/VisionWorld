#pragma once

#include <VWClientCore/Things/OwnChanges.hpp>

#include <cstddef>
#include <cstdint>
#include <deque>
#include <optional>

namespace vw::client {

/// What the player did to things and the server has stored, so that they can take it back, one
/// step after the other.
class BuildHistory {
public:
    using Change = OwnChanges::Change;

    /// The server stored what it was asked with that number.
    void hear(std::uint32_t number, const Change& change);

    /// Null when nothing is left.
    [[nodiscard]] const Change* newest() const { return done_.empty() ? nullptr : &done_.back(); }
    void forget_newest() { done_.pop_back(); }
    /// The server was asked with that number to undo the newest, which is forgotten.
    void undo_newest(std::uint32_t number);

    /// What undoes it.
    [[nodiscard]] static Change opposite(const Change& change);

private:
    struct Undoing {
        std::uint32_t number = 0;
        ThingId thing{};
    };

    static constexpr std::size_t kMost = 200;

    /// The newest last.
    std::deque<Change> done_;
    /// The player takes back one step at a time.
    std::optional<Undoing> undoing_;
};

}  // namespace vw::client
