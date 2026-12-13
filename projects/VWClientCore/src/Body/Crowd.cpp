#include <VWClientCore/Body/Crowd.hpp>

namespace vw::client {

using namespace body;

namespace {

/// Closer than this people look at each other, in metres for two of life size.
constexpr float kNearMetres = 5.0F;
/// Further away than this from the player nobody sees where someone looks.
constexpr float kLooksMatterMetres = 14.0F;
/// Everyone looks for somebody once in so many frames.
constexpr std::uint32_t kFramesPerLook = 12;
/// Apart from the traits of how somebody moves.
constexpr std::uint32_t kWaitTrait = 900;

}  // namespace

void Crowd::meet(std::span<const Person> people, const Vector3& viewer) {
    ++frame_;
    members_.clear();
    for (std::size_t i = 0; i < people.size(); ++i) {
        const auto& person = people[i];
        auto found = known_.find(person.player);
        if (found != known_.end() && found->second.shape != person.shape) {
            known_.erase(found);
            found = known_.end();
        }
        if (found == known_.end()) {
            const BodyMotion motion{*person.shape, static_cast<std::uint64_t>(person.player)};
            // Not everybody in the same frame.
            const auto waited = trait(static_cast<std::uint64_t>(person.player), kWaitTrait) * kUnseenSeconds;
            found = known_.emplace(person.player, Member{motion, person.shape, waited}).first;
            found->second.level = DetailLevel::at(person.metres_away, i);
        }
        auto& member = found->second;
        member.last_seen = frame_;
        member.level = DetailLevel::next(member.level, person.metres_away, i);
        member.eyes = person.place.feet +
                      Vector3{0.0F, person.shape->eye_height() * person.place.scale, 0.0F};
        members_.push_back(&member);
    }
    std::erase_if(known_, [this](const auto& entry) { return entry.second.last_seen != frame_; });
    for (std::size_t i = 0; i < people.size(); ++i) {
        if ((frame_ + i) % kFramesPerLook == 0) {
            find_somebody(i, people, viewer);
        }
    }
}

void Crowd::find_somebody(std::size_t index, std::span<const Person> people, const Vector3& viewer) {
    auto& member = *members_[index];
    member.is_near_somebody = false;
    if (!people[index].is_in_view || people[index].is_on_show ||
        people[index].metres_away > kLooksMatterMetres) {
        return;
    }
    const auto size = people[index].place.scale;
    auto nearest = length(viewer - member.eyes);
    member.near = PlayerId{};
    member.is_near_somebody = nearest < kNearMetres * size;
    for (std::size_t other = 0; other < people.size(); ++other) {
        const auto metres = length(members_[other]->eyes - member.eyes);
        if (other != index && !people[other].is_on_show && metres < nearest && metres < kNearMetres * size) {
            nearest = metres;
            member.near = people[other].player;
            member.is_near_somebody = true;
        }
    }
}

std::optional<Vector3> Crowd::seen_by(std::size_t index, const Vector3& viewer) const {
    const auto& member = *members_[index];
    if (!member.is_near_somebody) {
        return std::nullopt;
    }
    if (member.near == PlayerId{}) {
        return viewer;
    }
    const auto other = known_.find(member.near);
    return other == known_.end() ? std::nullopt : std::optional{other->second.eyes};
}

}  // namespace vw::client
