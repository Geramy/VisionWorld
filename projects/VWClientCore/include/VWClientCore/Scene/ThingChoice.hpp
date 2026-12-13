#pragma once

#include <VWClientCore/Scene/SceneModels.hpp>
#include <VWShared/Avatar/Vector3.hpp>

#include <array>
#include <cstddef>
#include <cstdint>
#include <span>

namespace vw::client {

/// Which things of a block are large enough to be drawn, and how fine, sorted by their meshes.
/// It stays right until the viewer has moved so far that one of them has to change.
class ThingChoice {
public:
    static constexpr std::size_t kMost = 64;
    /// Places of things in the block.
    using Places = std::array<std::uint8_t, kMost>;

    /// Things with the same mesh, one behind the other in places().
    struct Run {
        std::uint32_t mesh;
        std::uint16_t first;
        std::uint16_t count;
    };
    /// From where it is seen. `pixels` is how many of them a metre covers that is one metre away.
    struct Viewer {
        avatar::Vector3 place;
        float pixels;
    };
    /// What matters of a thing.
    struct Thing {
        std::uint32_t model;
        /// From the viewer to its middle.
        float metres;
        /// Of the ball around it.
        float radius;
        float longest_side;
        /// How much larger than its model it is.
        float scale;
    };

    /// For other things. Nothing is known of them.
    void forget();
    /// Something of it has changed, but the same things are there.
    void expire() { way_left_ = -1.0F; }
    [[nodiscard]] bool is_good(const Viewer& viewer) const;

    /// Then take() for each thing in the order of their places, and finish().
    void begin(const Viewer& viewer);
    void take(std::uint8_t place, const Thing& thing, const SceneModels& models);
    void finish();

    [[nodiscard]] std::span<const Run> runs() const { return std::span{runs_}.first(run_count_); }
    [[nodiscard]] const Places& places() const { return places_; }

private:
    /// What covers fewer pixels from side to side is left out.
    static constexpr float kSmallestPixels = 1.5F;

    [[nodiscard]] bool is_worth_it(std::uint8_t place, const Thing& thing);
    void count(std::uint8_t place, std::uint32_t mesh);

    Places places_{};
    std::array<Run, kMost> runs_{};
    std::size_t run_count_ = 0;
    std::array<std::uint8_t, kMost> levels_{};
    /// The run of each thing, until finish().
    std::array<std::uint8_t, kMost> run_of_{};
    Viewer viewer_{};
    /// How far the viewer may go from `viewer_`, in metres.
    float way_left_ = -1.0F;
};

}  // namespace vw::client
