#pragma once

#include <VWClientCore/Scene/SceneModel.hpp>

#include <array>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <span>
#include <vector>

namespace vw::client {

/// The models there are, and how fine each is drawn. Every level of every model has a number,
/// its mesh.
class SceneModels {
public:
    struct Mesh {
        std::uint32_t model;
        std::uint32_t level;
    };

    /// Until a thing has been seen.
    static constexpr std::uint8_t kNoLevel = 0xFF;

    /// Returns the number of the model. Not during a frame.
    std::uint32_t add(const SceneModel& model);

    [[nodiscard]] const SceneModel& at(std::uint32_t model) const { return models_[model]; }

    /// A level, and between which distances from the viewer it may stay, in metres.
    struct Choice {
        std::uint8_t level;
        float nearest;
        float furthest;
    };

    /// How far beyond the right place for a change it comes at the latest, so that nothing
    /// flickers between two levels. Who chooses anyway already changes what is beyond kSoon,
    /// and so has some way left until the next time.
    static constexpr float kClearly = 1.09F;
    static constexpr float kSoon = 1.055F;

    /// The finest level whose usual triangle still covers kSmallestTriangle pixels. `pixels`
    /// is how many of them a metre of the model at size 1 covers that is one metre away.
    /// `last` is the level until now.
    [[nodiscard]] Choice choose(std::uint32_t model, float pixels, float metres, std::uint8_t last) const {
        const auto& needs = needs_[model];
        const auto level = level_of(needs, pixels / metres, last);
        return {.level = level,
                .nearest = level == 0 ? 0.0F : pixels / (needs.pixels[level - 1U] * kClearly),
                .furthest = level + 1 == needs.levels ? std::numeric_limits<float>::infinity()
                                                      : pixels * kClearly / needs.pixels[level]};
    }

    [[nodiscard]] std::uint32_t mesh(std::uint32_t model, std::uint8_t level) const {
        return needs_[model].first_mesh + level;
    }
    [[nodiscard]] const std::vector<Mesh>& meshes() const { return meshes_; }
    /// The numbers of all meshes, so that the state changes as seldom as it can.
    [[nodiscard]] std::span<const std::uint32_t> in_drawing_order() const { return order_; }

private:
    /// In pixels. Smaller ones cost the graphics chip more than they show.
    static constexpr float kSmallestTriangle = 8.0F;
    /// A triangle on something round covers on average half of what it would from straight ahead.
    static constexpr float kFacing = 0.5F;

    struct Needs {
        /// From how many pixels on a level is used; 0 for the last one.
        std::array<float, SceneModel::kMostLevels> pixels{};
        std::uint32_t first_mesh = 0;
        std::uint8_t levels = 1;
    };

    [[nodiscard]] static std::uint8_t level_of(const Needs& needs, float pixels, std::uint8_t last) {
        if (last < needs.levels && pixels * kSoon >= needs.pixels[last] &&
            (last == 0 || pixels < needs.pixels[last - 1U] * kSoon)) {
            return last;
        }
        std::uint8_t level = 0;
        while (pixels < needs.pixels[level]) {
            ++level;
        }
        return level;
    }

    std::vector<SceneModel> models_;
    std::vector<Needs> needs_;
    std::vector<Mesh> meshes_;
    std::vector<std::uint32_t> order_;
};

}  // namespace vw::client
