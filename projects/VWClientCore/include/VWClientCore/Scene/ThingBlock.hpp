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

    /// Takes as many as it has room for. `number` is another one each time.
    void fill(std::span<const SceneThing> things, const SceneModels& models, std::uint32_t number);
    [[nodiscard]] std::uint32_t filled() const { return filled_; }
    [[nodiscard]] std::uint32_t model(std::size_t place) const { return models_[place]; }
    /// Of the ball around all its things, from the corner of the cell.
    [[nodiscard]] const avatar::Vector3& middle() const { return middle_; }

    void hide(std::size_t place, bool is_hidden);

    /// Writes down which things an eye may see that are not too small, and returns how many.
    [[nodiscard]] std::size_t find_seen(const CellSight& sight, Places& seen) const;

    struct Near {
        /// From the viewer to the middle of a thing, wherever they look.
        float metres;
        /// Leaves out those of which a flat picture on the ground would look lower than this, in
        /// metres at a distance of one metre.
        float smallest_below = 0.0F;
    };
    [[nodiscard]] std::size_t find_near(const CellSight& sight, const Near& wanted, Places& near) const;

    /// The mesh that a thing in view is drawn with.
    [[nodiscard]] std::uint32_t choose_mesh(std::size_t place, const CellSight& sight,
                                            const SceneModels& models);

    [[nodiscard]] SceneInstance instance(std::size_t place, const SceneStand& cell) const {
        auto placed = instances_[place];
        if (cell.turn == avatar::Rotation{}) {
            placed.place = placed.place + cell.place;
        } else {
            placed.place = cell.place_of(placed.place);
            placed.turn = cell.turn * placed.turn;
        }
        return placed;
    }

private:
    /// What covers fewer pixels from side to side is left out.
    static constexpr float kSmallestPixels = 1.5F;

    using Row = std::array<float, kThings>;
    using Marks = std::array<std::int32_t, kThings>;

    /// Writes down the places with a mark, and returns how many there are.
    [[nodiscard]] std::size_t gather(const Marks& marks, Places& places) const;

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
    /// As they stand in the cell.
    std::array<SceneInstance, kThings> instances_{};
    std::size_t count_ = 0;
    std::uint32_t filled_ = 0;
    /// The ball around all of them.
    avatar::Vector3 middle_;
    float whole_ = 0.0F;
};

}  // namespace vw::client
