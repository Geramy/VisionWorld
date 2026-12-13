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
    [[nodiscard]] std::optional<SceneMove> follow(const Scene& scene) {
        const auto before = std::exchange(scene_, scene);
        return before && *before != scene
                   ? std::optional{SceneMove::between(*before, scene)}
                   : std::nullopt;
    }

private:
    std::optional<Scene> scene_;
};

}  // namespace vw::client
