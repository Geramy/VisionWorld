#pragma once

#include <VWClientCore/Scene/SceneList.hpp>
#include <VWClientCore/Things/ThingsMoment.hpp>

#include <array>
#include <cstddef>
#include <map>
#include <vector>

namespace vw::client {

/// Puts what people built into the list of drawn things, a cell for each square. What has not
/// changed since the last frame is not worked out again.
class ThingScene {
public:
    /// Adds a model for each of things::kShapes. `list` must outlive this.
    explicit ThingScene(SceneList& list);

    /// Before SceneList::look. `origin` is where the scene begins.
    void follow(const ThingsMoment& things, const wire::WorldPosition& origin);

    /// Null for a model of somebody else.
    [[nodiscard]] const things::ShapeFacts* shape_of(std::uint32_t model) const;

private:
    struct Square {
        /// What the cell was filled from.
        KnownThings::Things things;
        SceneList::Cell cell;
    };

    [[nodiscard]] static SceneModel model_of(things::Shape shape);
    /// How the frame of a city stands in the scene, at `corner` in it.
    [[nodiscard]] SceneStand stand_of(const land::CityPlace& city, const things::ThingPlace& corner) const;
    [[nodiscard]] SceneThing scene_thing(const things::Thing& thing,
                                         const avatar::Vector3& place) const;
    void fill(const things::ThingPlace& corner, const Square& square);
    void hide(const Square& square);
    void show_own(const std::vector<CityThing>& own);

    SceneList& list_;
    wire::WorldPosition origin_;
    std::array<std::uint32_t, things::kShapes.size()> models_{};
    std::map<things::ThingSquare, Square> squares_;
    std::vector<ThingId> hidden_;
    std::vector<CityThing> own_;
    /// One for each of `own_`, as they may lie in several cities. Kept when fewer are left.
    std::vector<SceneList::Cell> own_cells_;
    /// Only there so that filling takes no new memory each time.
    std::vector<SceneThing> filling_;
};

}  // namespace vw::client
