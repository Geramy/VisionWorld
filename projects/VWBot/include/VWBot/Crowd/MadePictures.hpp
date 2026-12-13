#pragma once

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <optional>
#include <vector>

namespace vw::bot {

/// The pictures of the world that the server made, as far as any bot got them. Each of its
/// steps makes one for everybody. Their ticks have gaps where the server had no time for a
/// step, so this says how many there were to get, however busy the machine is.
class MadePictures {
public:
    void note(std::uint32_t tick) {
        first_ = first_.value_or(tick);
        // The difference stays correct when the counter wraps around.
        const auto place = static_cast<std::int32_t>(tick - *first_);
        if (place < 0) {
            return;
        }
        const auto index = static_cast<std::size_t>(place);
        is_made_.resize(std::max(is_made_.size(), index + 1));
        is_made_[index] = true;
    }

    /// How many there are from `tick` on.
    [[nodiscard]] std::uint64_t count_since(std::uint32_t tick) const {
        const auto place = static_cast<std::int32_t>(tick - first_.value_or(tick));
        const auto skipped = std::min(is_made_.size(), static_cast<std::size_t>(std::max(place, 0)));
        return static_cast<std::uint64_t>(std::count(
            is_made_.begin() + static_cast<std::ptrdiff_t>(skipped), is_made_.end(), true));
    }
    [[nodiscard]] std::uint64_t count() const { return count_since(first_.value_or(0)); }

private:
    std::optional<std::uint32_t> first_;
    /// By the ticks since the first. One bit each, as bots may stay for days.
    std::vector<bool> is_made_;
};

}  // namespace vw::bot
