#pragma once

#include <VWShared/Core/Ids.hpp>

#include <bit>
#include <cstddef>
#include <cstdint>
#include <optional>
#include <utility>
#include <vector>

namespace vw::server {

/// People in a row. Whoever is taken from the front usually goes to the end again, so nothing
/// is asked from the system once it was as long as it gets.
class TurnQueue {
public:
    struct Entry {
        PlayerId player{};
        std::uint32_t slot = 0;
        /// The tick of their last turn.
        std::uint32_t last = 0;
    };

    [[nodiscard]] bool is_empty() const { return count_ == 0; }
    /// Not for an empty queue, like pop().
    [[nodiscard]] const Entry& front() const { return ring_[first_]; }

    Entry pop() {
        const auto entry = ring_[first_];
        first_ = (first_ + 1) & (ring_.size() - 1);
        --count_;
        return entry;
    }
    void push_back(const Entry& entry) {
        make_room();
        ring_[(first_ + count_) & (ring_.size() - 1)] = entry;
        ++count_;
    }
    void push_front(const Entry& entry) {
        make_room();
        first_ = (first_ + ring_.size() - 1) & (ring_.size() - 1);
        ring_[first_] = entry;
        ++count_;
    }
    /// Whoever it is, wherever they stand. Looks at everybody.
    std::optional<Entry> take_out(PlayerId player) {
        std::optional<Entry> found;
        for (auto left = count_; left > 0; --left) {
            const auto entry = pop();
            if (entry.player == player) {
                found = entry;
            } else {
                push_back(entry);
            }
        }
        return found;
    }

private:
    void make_room() {
        if (count_ < ring_.size()) {
            return;
        }
        std::vector<Entry> larger;
        larger.reserve(std::bit_ceil(count_ + 8));
        for (std::size_t i = 0; i < count_; ++i) {
            larger.push_back(ring_[(first_ + i) & (ring_.size() - 1)]);
        }
        larger.resize(larger.capacity());
        ring_ = std::move(larger);
        first_ = 0;
    }

    /// As long as a power of two.
    std::vector<Entry> ring_;
    std::size_t first_ = 0;
    std::size_t count_ = 0;
};

}  // namespace vw::server
