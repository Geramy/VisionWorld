#include <VWClientCore/Body/BuildRule.hpp>

#include "Growth.hpp"

#include <cmath>

namespace vw::client {

using avatar::AvatarLook;
using avatar::Bone;
using avatar::Skeleton;

namespace {

/// Longer legs go into the ground until somebody lifts the body, see FormFile::apply().
float eyes_above_soles(const BodyShape& shape, const AvatarLook& look) {
    const Growth growth{shape, look};
    const auto grown = growth.shape();
    const auto sole = grown.place(Bone::LeftFoot).y - shape.place(Bone::LeftFoot).y * growth.larger(Bone::LeftFoot);
    return grown.eye_height() - sole;
}

}  // namespace

BuildRule::BuildRule(const PersonFile& person, const FormFile& form) {
    for (std::size_t i = 0; i < ends_.size(); ++i) {
        const auto slider = Skeleton::kSliders.id_at(i);
        for (const bool is_high : {false, true}) {
            AvatarLook look;
            look.set_slider(slider, is_high ? 1.0F : -1.0F);
            if (look.has_sliders()) {
                const auto& shape = person.shape();
                ends_[i][is_high ? 1 : 0] = {.taller = eyes_above_soles(shape, look) / shape.eye_height(),
                                             .broader = form.broader(person, slider, is_high)};
            }
        }
    }
}

Build BuildRule::of(const AvatarLook& look) const {
    Build build;
    for (std::size_t i = 0; i < ends_.size(); ++i) {
        const auto amount = look.slider(Skeleton::kSliders.id_at(i));
        const auto& end = ends_[i][amount > 0.0F ? 1 : 0];
        build.taller *= 1.0F + std::abs(amount) * (end.taller - 1.0F);
        build.broader *= 1.0F + std::abs(amount) * (end.broader - 1.0F);
    }
    return build;
}

}  // namespace vw::client
