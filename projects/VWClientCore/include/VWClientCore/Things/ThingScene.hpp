#pragma once

#include <VWClientCore/Scene/SceneList.hpp>
#include <VWClientCore/Things/ThingsMoment.hpp>
#include <VWClientCore/World/Scene.hpp>
#include <VWClientCore/Timing/LastUse.hpp>

#include <array>
#include <cstddef>
#include <map>
#include <optional>
#include <utility>
#include <vector>

namespace vw::client {

/// Puts what people built into the list of drawn things, a cell for each square. What has not
/// changed since the last frame is not worked out again.
class ThingScene {
public:
    /// Adds a model for each of things::kShapes. `list` must outlive this.
    explicit ThingScene(SceneList& list);

    /// Before SceneList::look.
    void follow(const ThingsMoment& things, const Scene& scene);

    /// From now on `model` is drawn for what was imported with that file, and a box no longer.
    void show(const things::ModelForm& form, std::uint32_t model);
    /// Those that were met since the last call and for which nobody has called show().
    [[nodiscard]] std::vector<things::ModelForm> take_unknown() { return std::exchange(unknown_, {}); }
    /// Imported models that nothing around has had for a while. Boxes stand for them from now on, and
    /// whoever meets one again finds it in take_unknown().
    [[nodiscard]] std::vector<things::ModelForm> let_go(TimePoint now);
    /// Null for what somebody imported.
    [[nodiscard]] const things::ShapeFacts* shape_of(std::uint32_t model) const;
    /// The model number in the scene list for a shape or imported form.
    [[nodiscard]] std::uint32_t model_for(const things::ThingForm& form);

private:
    struct Square {
        /// What the cell was filled from.
        KnownThings::Things things;
        SceneList::Cell cell;
    };

    [[nodiscard]] static SceneModel model_of(things::Shape shape);
    /// How the frame of a city stands in the scene, at `corner` in it.
    [[nodiscard]] SceneStand stand_of(const land::CityPlace& city, const things::ThingPlace& corner) const;
    [[nodiscard]] SceneThing scene_thing(const things::Thing& thing, const avatar::Vector3& place);
    void fill(const things::ThingPlace& corner, const Square& square);
    void hide(const Square& square);
    void show_own(const std::vector<CityThing>& own);

    SceneList& list_;
    Scene scene_;
    std::array<std::uint32_t, things::kShapes.size()> models_{};
    struct Imported {
        things::ModelForm form;
        /// Empty while the device does not have it.
        std::optional<std::uint32_t> model;
        LastUse last_use;
    };

    /// By their files.
    std::map<Sha256::Digest, Imported> imported_;
    TimePoint next_look_{};
    std::vector<things::ModelForm> unknown_;
    std::map<things::ThingSquare, Square> squares_;
    std::vector<ThingId> hidden_;
    std::vector<CityThing> own_;
    /// One for each of `own_`, as they may lie in several cities. Kept when fewer are left.
    std::vector<SceneList::Cell> own_cells_;
    /// Only there so that filling takes no new memory each time.
    std::vector<SceneThing> filling_;
};

}  // namespace vw::client
