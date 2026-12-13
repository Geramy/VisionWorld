#pragma once

#include <VWClientCore/Scene/CellSight.hpp>
#include <VWClientCore/Scene/SceneInstance.hpp>
#include <VWClientCore/Scene/SceneModels.hpp>
#include <VWClientCore/Scene/SceneThing.hpp>

#include <array>
#include <cstddef>
#include <cstdint>
#include <span>

namespace vw::client {

/// Some things of one cell. What has to be read of all of them in every frame lies side by
/// side, so the processor works on several at once.
class ThingBlock {
public:
    static constexpr std::size_t kThings = 64;
    /// Places of things in the block.
    using Places = std::array<std::uint8_t, kThings>;

    /// Takes as many as it has room for.
    void fill(std::span<const SceneThing> things, const SceneModels& models);
    /// Of the ball around all its things, from the corner of the cell.
    [[nodiscard]] const avatar::Vector3& middle() const { return middle_; }

    void hide(std::size_t place, bool is_hidden);

    /// Writes down which things an eye may see that are not too small, and returns how many.
    [[nodiscard]] std::size_t find_seen(const CellSight& sight, Places& seen) const;

    /// The mesh that a thing in view is drawn with.
    [[nodiscard]] std::uint32_t choose_mesh(std::size_t place, const CellSight& sight,
                                            const SceneModels& models);

    [[nodiscard]] SceneInstance instance(std::size_t place, const avatar::Vector3& corner) const {
        auto placed = instances_[place];
        placed.place = placed.place + corner;
        return placed;
    }

private:
    /// What covers fewer pixels from side to side is left out.
    static constexpr float kSmallestPixels = 1.5F;

    using Row = std::array<float, kThings>;

    void fit_around_all();

    /// The ball around each thing.
    alignas(64) Row x_{};
    alignas(64) Row y_{};
    alignas(64) Row z_{};
    alignas(64) Row radius_{};
    /// As seen; less than nothing for what is hidden, and for places without a thing.
    alignas(64) Row reach_{};
    /// The longest side.
    alignas(64) Row length_{};
    /// How much larger than its model it is.
    Row scale_{};
    std::array<std::uint32_t, kThings> models_{};
    std::array<std::uint8_t, kThings> levels_{};
    /// The places are measured from the corner of the cell.
    std::array<SceneInstance, kThings> instances_{};
    std::size_t count_ = 0;
    /// The ball around all of them.
    avatar::Vector3 middle_;
    float whole_ = 0.0F;
};

}  // namespace vw::client
