#pragma once

#include <VWClientCore/Menu/SideButtons.hpp>

#include <array>
#include <atomic>
#include <cstdint>
#include <string_view>

namespace vw::client {

/// How much waits for the player on a page, such as messages. Its button shows the number.
/// Any thread may ask and tell.
class PageCounts {
public:
    /// Pages without a button do not count.
    void set(std::string_view page, std::uint32_t count) {
        if (const auto button = SideButtons::button_of(page)) {
            counts_[*button] = count;
        }
    }

    [[nodiscard]] std::uint32_t of(std::string_view page) const {
        const auto button = SideButtons::button_of(page);
        return button ? counts_[*button].load() : 0;
    }

private:
    std::array<std::atomic<std::uint32_t>, SideButtons::kAll.size()> counts_{};
};

}  // namespace vw::client
