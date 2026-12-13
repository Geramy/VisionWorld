#pragma once

#include <VWClientCore/Movement/WalkInput.hpp>

#include <cstdint>

namespace vw::client {

/// What a key of a keyboard is for while it is down.
enum class WalkKey : std::uint8_t { Forward, Back, Left, Right, Run };

/// The keys of a keyboard that are down.
class WalkKeys {
public:
    void set(WalkKey key, bool is_down) {
        const auto bit = std::uint8_t{1} << static_cast<std::uint8_t>(key);
        down_ = static_cast<std::uint8_t>(is_down ? down_ | bit : down_ & ~bit);
    }
    void release_all() { down_ = 0; }

    [[nodiscard]] WalkInput read() const;

private:
    [[nodiscard]] float is_down(WalkKey key) const {
        return static_cast<float>(down_ >> static_cast<std::uint8_t>(key) & 1);
    }

    std::uint8_t down_ = 0;
};

}  // namespace vw::client
