#include <VWClientCore/Loose/LooseScene.hpp>

#include <VWClientCore/World/FrameTurn.hpp>
#include <VWLoose/Things/LooseCatalogue.hpp>
#include <VWLoose/Things/ThingBodyId.hpp>
#include <VWShared/Core/WorldPosition.hpp>

#include <algorithm>

namespace vw::client {

LooseScene::LooseScene(SceneList& list, ThingScene& things)
    : list_(list), things_(things), cell_(list_.add()) {}

std::optional<things::ThingForm> LooseScene::form_for(physics::KindId kind) {
    using loose::LooseCatalogue;
    using loose::LooseKind;
    if (kind == LooseCatalogue::number(LooseKind::Ball)) {
        // Radius 0.11 m -> diameter 220 mm.
        return things::ThingForm{.shape = things::Shape::Ball,
                                 .material = things::Material::Rubber,
                                 .color = 0xD9'3A'32,
                                 .size = things::ThingSize::cube(220)};
    }
    if (kind == LooseCatalogue::number(LooseKind::Crate)) {
        // Half-extents 0.20 m -> 400 mm cube.
        return things::ThingForm{.shape = things::Shape::Box,
                                 .material = things::Material::Wood,
                                 .color = 0xB8'86'4B,
                                 .size = things::ThingSize::cube(400)};
    }
    return std::nullopt;
}

std::optional<LooseScene::Resolved> LooseScene::resolve_form(const ShownThing& item,
                                                             const ThingsMoment* built) const {
    if (built != nullptr &&
        item.kind == loose::LooseCatalogue::number(loose::LooseKind::Placed)) {
        for (const auto& [square, list] : built->squares) {
            static_cast<void>(square);
            for (const auto& candidate : *list) {
                if (loose::body_id_of(candidate.id) == item.thing) {
                    if (std::ranges::binary_search(built->hidden, candidate.id)) {
                        return std::nullopt;
                    }
                    return candidate.hold == things::Hold::Loose
                               ? std::optional{Resolved{candidate.form, candidate.id}}
                               : std::nullopt;
                }
            }
        }
    }
    if (auto form = form_for(item.kind)) {
        return Resolved{std::move(*form), ThingId{}};
    }
    return std::nullopt;
}

void LooseScene::follow(std::span<const ShownThing> loose, const Scene& scene,
                        const ThingsMoment* built) {
    filling_.clear();
    if (loose.empty()) {
        list_.fill(cell_, filling_);
        return;
    }
    const auto scene_turn_inv = FrameTurn::of(scene.frame()).back();
    list_.place(cell_, {});
    filling_.reserve(loose.size());
    for (const auto& item : loose) {
        const auto resolved = resolve_form(item, built);
        if (!resolved) {
            continue;
        }
        const auto& form = resolved->form;
        const auto raw_id = static_cast<std::uint64_t>(resolved->id);
        const bool is_model = form.model.has_value();
        const auto pos = scene.from(position_of(item.place));
        const auto turn = (scene_turn_inv * item.turn).normalized();
        filling_.push_back({.model = things_.model_for(form),
                            .place = {pos.x(), pos.y(), pos.z()},
                            .turn = {turn.x, turn.y, turn.z, turn.w},
                            .size = form.size.metres(),
                            .record = is_model ? static_cast<std::uint32_t>(raw_id & 0xFFFFFFFFULL)
                                               : static_cast<std::uint32_t>(form.material),
                            .color = is_model ? static_cast<std::uint32_t>(raw_id >> 32U) : form.color});
    }
    list_.fill(cell_, filling_);
}

}  // namespace vw::client
