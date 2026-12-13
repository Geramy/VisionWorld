#pragma once

#include <VWClientCore/World/SceneMove.hpp>

#include <optional>
#include <utility>

namespace vw::client {

/// For whoever keeps places of the scene from picture to picture: tells how to take them
/// along when it begins somewhere else.
class SceneFollower {
public:
    /// Once for each picture. Empty while the scene begins where it did.
    [[nodiscard]] std::optional<SceneMove> follow(const wire::WorldPosition& origin) {
        const auto before = std::exchange(origin_, origin);
        return before && length(offset_between(*before, origin)) > 0.0F
                   ? std::optional{SceneMove::between(*before, origin)}
                   : std::nullopt;
    }

private:
    std::optional<wire::WorldPosition> origin_;
};

}  // namespace vw::client
