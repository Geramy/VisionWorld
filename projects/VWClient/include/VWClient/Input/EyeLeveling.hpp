#pragma once

#include <VWClientCore/View/EyeLevel.hpp>

#include <optional>

namespace vw::client {

/// Keeps an EyeLevel up to date with the player's neck, and writes down what it measured.
class EyeLeveling {
public:
    /// `level` must outlive this.
    explicit EyeLeveling(EyeLevel& level) : level_(level) {}

    /// Call it once a frame. `neck` is how high it is; nothing happens before it is found.
    void follow(const std::optional<float>& neck, bool is_moving, float seconds);

    [[nodiscard]] float lift() const { return level_.lift(); }
    /// How high the player has their eyes in their room when they sit or stand upright.
    [[nodiscard]] float usual() const { return level_.avatars_eyes() - level_.lift(); }

private:
    EyeLevel& level_;
};

}  // namespace vw::client
