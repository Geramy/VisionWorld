#pragma once

#include <VWClientCore/Loose/ShownThing.hpp>
#include <VWClientCore/Scene/SceneList.hpp>
#include <VWClientCore/Things/ThingScene.hpp>
#include <VWClientCore/Things/ThingsMoment.hpp>
#include <VWClientCore/World/Scene.hpp>

#include <optional>
#include <span>
#include <vector>

namespace vw::client {

/// Puts loose (physically simulated) things into the shared SceneList so ThingPass draws them
/// with the same meshes, materials, models and shadows as built things.
class LooseScene {
public:
    /// Both `list` and `things` must outlive this.
    LooseScene(SceneList& list, ThingScene& things);

    /// Updates the loose cell for this frame before `SceneList::look`.
    /// `built` is optional; when provided, physical placed things inherit their built ThingForm.
    void follow(std::span<const ShownThing> loose, const Scene& scene,
                const ThingsMoment* built = nullptr);

    /// Default visual form for a built-in loose kind (Ball, Crate), or empty if unknown.
    [[nodiscard]] static std::optional<things::ThingForm> form_for(physics::KindId kind);

private:
    struct Resolved {
        things::ThingForm form;
        ThingId id{};
    };
    [[nodiscard]] std::optional<Resolved> resolve_form(const ShownThing& item,
                                                       const ThingsMoment* built) const;

    SceneList& list_;
    ThingScene& things_;
    SceneList::Cell cell_{};
    std::vector<SceneThing> filling_;
};

}  // namespace vw::client
