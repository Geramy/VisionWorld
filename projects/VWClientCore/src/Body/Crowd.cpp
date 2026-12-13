#include <VWClientCore/Body/Crowd.hpp>

#include <algorithm>
#include <cstddef>
#include <utility>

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
/// A view that fills costs time at once. When it empties, finer levels can wait.
constexpr float kEmptiesSeconds = 3.0F;
/// How long someone takes from one level to the next.
constexpr float kChangeSeconds = 0.3F;
/// Both levels are drawn until then, so never for many at a time.
constexpr std::ptrdiff_t kMostChanging = 6;

}  // namespace

void Crowd::meet(std::span<const Person> people, const Vector3& viewer) {
    ++frame_;
    members_.clear();
    for (std::size_t i = 0; i < people.size(); ++i) {
        const auto& person = people[i];
        auto found = known_.find(person.player);
        if (found == known_.end()) {
            const BodyMotion motion{*person.shape, static_cast<std::uint64_t>(person.player)};
            // Not everybody in the same frame.
            const auto waited = trait(static_cast<std::uint64_t>(person.player), kWaitTrait) * kUnseenSeconds;
            found = known_.emplace(person.player, Member{motion, person.shape, waited}).first;
        }
        auto& member = found->second;
        if (member.shape != person.shape) {
            member.motion.take_shape(*person.shape);
            member.shape = person.shape;
        }
        member.last_seen = frame_;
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

void Crowd::choose_levels(std::span<const Person> people, float seconds) {
    const auto now = static_cast<float>(std::ranges::count(people, true, &Person::is_in_view));
    const auto fewer = in_view_ + (now - in_view_) * std::min(seconds / kEmptiesSeconds, 1.0F);
    in_view_ = people.empty() ? 0.0F : std::max(now, fewer);
    const auto limits = DetailLimits::with_in_view(in_view_).times(nearness_);
    auto changing = std::ranges::count_if(members_, [](const Member* member) { return member->detail.share < 1.0F; });
    std::size_t rank = 0;
    for (std::size_t i = 0; i < people.size(); ++i) {
        auto& [level, before, share] = members_[i]->detail;
        const bool was_in_view = std::exchange(members_[i]->was_in_view, people[i].is_in_view);
        if (!people[i].is_in_view) {
            share = 1.0F;
            continue;
        }
        const auto metres = people[i].metres_away / nearness_;
        const auto next = was_in_view ? DetailLevel::next(level, metres, rank, limits)
                                      : DetailLevel::at(metres, rank, limits);
        ++rank;
        share = was_in_view ? std::min(share + seconds / kChangeSeconds, 1.0F) : 1.0F;
        if (next == level || share < 1.0F || (was_in_view && changing >= kMostChanging)) {
            continue;
        }
        before = std::exchange(level, next);
        if (was_in_view) {
            share = 0.0F;
            ++changing;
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
