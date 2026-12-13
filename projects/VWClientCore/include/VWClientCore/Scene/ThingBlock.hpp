#pragma once

#include <VWClientCore/Scene/CellSight.hpp>
#include <VWClientCore/Scene/SceneInstance.hpp>
#include <VWClientCore/Scene/SceneModels.hpp>
#include <VWClientCore/Scene/SceneThing.hpp>
#include <VWClientCore/Scene/ThingChoice.hpp>

#include <array>
#include <cstddef>
#include <cstdint>
#include <span>

namespace vw::client {

/// Some things of one cell. What has to be read of all of them in every frame lies side by
/// side, so the processor works on several at once.
class ThingBlock {
public:
    static constexpr std::size_t kThings = ThingChoice::kMost;
    using Places = ThingChoice::Places;
    /// One for each place, which is 1 or 0.
    using Marks = std::array<std::uint8_t, kThings>;
    enum class View { Outside, Partly, Inside };

    /// Takes as many as it has room for. `number` is another one each time.
    void fill(std::span<const SceneThing> things, const SceneModels& models, std::uint32_t number);
    /// True when fill() with these would change nothing but show what is hidden.
    [[nodiscard]] bool holds(std::span<const SceneThing> things) const;
    /// For another cell, so that nobody takes what comes next for the same things.
    void empty();
    /// Another one after each empty().
    [[nodiscard]] std::uint32_t owner() const { return owner_; }
    /// Another one after each change of what is in it and to be seen.
    [[nodiscard]] std::uint32_t filled() const { return filled_; }
    [[nodiscard]] std::size_t count() const { return count_; }
    [[nodiscard]] bool is_hidden(std::size_t place) const { return reach_[place] < 0.0F; }
    [[nodiscard]] std::uint32_t model(std::size_t place) const { return models_[place]; }
    /// Of the ball around all its things, from the corner of the cell.
    [[nodiscard]] const avatar::Vector3& middle() const { return middle_; }

    /// `number` is another one each time, as for fill().
    void hide(std::size_t place, bool is_hidden, std::uint32_t number);

    /// Where its cell stands in the scene. Call it before anyone asks for instance() or stood().
    void stand_at(const SceneStand& cell);
    /// Another one after each change of where it stands.
    [[nodiscard]] std::uint32_t stood() const { return stood_; }

    /// How much of it one of the eyes has in view.
    [[nodiscard]] View seen_from(const CellSight& sight) const {
        const auto depth = sight.depth(middle_.x, middle_.y, middle_.z);
        return depth < -whole_ ? View::Outside : depth < whole_ ? View::Partly : View::Inside;
    }
    /// For a block that is partly in view: marks the things that an eye may see.
    void mark_seen(const CellSight& sight, Marks& seen) const;
    /// What to draw of it, whether it is in view or not. Almost always it is known already.
    [[nodiscard]] const ThingChoice& choice(const CellSight& sight, const SceneModels& models);

    /// False when all things are further away than that.
    [[nodiscard]] bool is_near(const CellSight& sight, float metres) const;
    /// False when all things and that many metres around them are out of view.
    [[nodiscard]] bool may_see_around(const CellSight& sight, float metres) const {
        return sight.depth(middle_.x, middle_.y, middle_.z) >= -(whole_ + metres);
    }

    /// As it stands in the scene.
    [[nodiscard]] const SceneInstance& instance(std::size_t place) const { return placed_[place]; }

private:
    using Row = std::array<float, kThings>;

    void fit_around_all();
    void place_all();

    /// The ball around each thing.
    alignas(64) Row x_{};
    alignas(64) Row y_{};
    alignas(64) Row z_{};
    alignas(64) Row radius_{};
    /// As seen; less than nothing for what is hidden, and for places without a thing.
    alignas(64) Row reach_{};
    Row longest_side_{};
    /// How much larger than its model it is.
    Row scale_{};
    std::array<std::uint32_t, kThings> models_{};
    ThingChoice choice_;
    /// As they stand in the cell.
    std::array<SceneInstance, kThings> instances_{};
    /// The same in the scene. Few pictures change them.
    std::array<SceneInstance, kThings> placed_{};
    SceneStand cell_;
    std::uint32_t stood_ = 0;
    std::size_t count_ = 0;
    std::uint32_t filled_ = 0;
    std::uint32_t owner_ = 0;
    /// The ball around all of them.
    avatar::Vector3 middle_;
    float whole_ = 0.0F;
};

}  // namespace vw::client
