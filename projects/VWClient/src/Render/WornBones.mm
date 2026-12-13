#include <VWClient/Render/WornBones.hpp>

#include <algorithm>
#include <functional>
#include <numeric>

namespace vw::client {
namespace {

std::span<const BoneFrames::Frame, BoneFrames::kCount> own_bones(const WornBones::Wearer& wearer) {
    return std::span<const BoneFrames::Frame, BoneFrames::kCount>{wearer.bones, BoneFrames::kCount};
}

}  // namespace

std::size_t WornBones::count_of(const PersonBody& body) {
    return BoneFrames::kCount + (body.worn() == nullptr ? 0 : body.worn()->places.size());
}

std::size_t WornBones::count_of(std::span<const PersonBody* const> bodies) {
    return std::transform_reduce(bodies.begin(), bodies.end(), std::size_t{0}, std::plus{},
                                 [](const auto* body) { return count_of(*body); });
}

const WornBones::Wearer* WornBones::find(PlayerId player) const {
    const auto found = std::ranges::find(wearers_, player, &Wearer::player);
    return found == wearers_.end() ? nullptr : &*found;
}

Hanging WornBones::hanging_of(const Wearer& wearer, std::size_t thing) {
    return thing < wearer.hangings.size() ? wearer.hangings[thing] : wearer.body->worn()->usual[thing];
}

void WornBones::write() const {
    for (const auto& wearer : wearers_) {
        const auto* const worn = wearer.body->worn();
        for (std::size_t i = 0; worn != nullptr && i < worn->places.size(); ++i) {
            auto hanging = hanging_of(wearer, i);
            const auto* holder = hanging.holder ? find(*hanging.holder) : &wearer;
            if (holder == nullptr) {
                holder = &wearer;
                hanging.size = 0.0F;
            }
            wearer.bones[BoneFrames::kCount + i] =
                worn->places[i].bone(hanging.frame(own_bones(*holder), holder->body->shape()));
        }
    }
}

std::optional<Hanging> WornBones::moved_onto(PlayerId player, std::size_t thing, avatar::Bone other) const {
    const auto* const wearer = find(player);
    if (wearer == nullptr || wearer->body->worn() == nullptr || thing >= wearer->body->worn()->places.size()) {
        return std::nullopt;
    }
    return hanging_of(*wearer, thing).onto(other, own_bones(*wearer), wearer->body->shape());
}

}  // namespace vw::client
