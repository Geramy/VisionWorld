#pragma once

#include <VWClientCore/Body/BodyMotion.hpp>
#include <VWClientCore/Body/DetailLevel.hpp>
#include <VWShared/Core/Ids.hpp>

#include <algorithm>
#include <map>
#include <span>
#include <vector>

namespace vw::client {

/// Moves everybody around, and lets them look at each other and at the player. People out
/// of view only take a step now and then, so that they are right when they come into it.
class Crowd {
public:
    struct Person {
        PlayerId player{};
        BodyPlace place;
        float metres_up = 0.0F;
        /// From the player's eyes, divided by the person's size.
        float metres_away = 0.0F;
        /// Must outlive the person.
        const BodyShape* shape = nullptr;
        bool is_in_view = true;
        /// Looks straight ahead, and nobody looks at them.
        bool is_on_show = false;
        /// Null for someone of whom only the place is known. Must live until advance() is done.
        const avatar::TrackedBody* tracked = nullptr;
    };

    /// Everybody walks on as they did in a scene that begins somewhere else.
    void carry(const SceneMove& move) {
        for (auto& [player, member] : known_) {
            member.motion.carry(move);
        }
    }

    /// So many at a time are on the way from one level to another, so never more are drawn in both.
    static constexpr std::size_t kMostChanging = 6;

    /// Everybody is drawn as finely as if they were `nearness` times as near. `sharpness` is that of
    /// the picture, where 1 stands for DetailLevel::kPixelsPerMetre. A
    /// sharper one, on a small screen, makes nobody finer.
    void draw_as_near(float nearness, float sharpness = 1.0F) {
        nearness_ = nearness;
        sharpness_ = std::min(sharpness, 1.0F);
    }

    /// `people` are sorted by `metres_away`, and `viewer` is where the player's eyes are.
    template <typename Ground>
    void advance(std::span<const Person> people, const avatar::Vector3& viewer,
                 const IGround<Ground>& ground, float seconds) {
        meet(people, viewer);
        choose_levels(people, seconds);
        for (std::size_t i = 0; i < people.size(); ++i) {
            const auto& person = people[i];
            auto& member = *members_[i];
            member.waited_seconds += seconds;
            if (!person.is_in_view && member.waited_seconds < kUnseenSeconds) {
                continue;
            }
            member.motion.advance({person.place, person.metres_up, seen_by(i, viewer), member.waited_seconds,
                                   person.tracked, person.is_on_show && person.tracked == nullptr},
                                  ground);
            member.waited_seconds = 0.0F;
        }
    }

    /// In the order of the people in the last advance(). Only up to date for those in view.
    [[nodiscard]] const avatar::BodyPose& pose(std::size_t index) const {
        return members_[index]->motion.pose();
    }
    [[nodiscard]] const DetailChange& detail(std::size_t index) const { return members_[index]->detail; }

private:
    /// How long people out of view stand still. In this time nobody gets further than one step.
    static constexpr float kUnseenSeconds = 0.1F;

    struct Member {
        BodyMotion motion;
        const BodyShape* shape;
        float waited_seconds;
        DetailChange detail{};
        bool was_in_view = false;
        /// Whom they might look at: someone, or the player themselves for a 0.
        PlayerId near{};
        bool is_near_somebody = false;
        avatar::Vector3 eyes{};
        std::uint32_t last_seen = 0;
    };

    void meet(std::span<const Person> people, const avatar::Vector3& viewer);
    /// Who comes into view has the right level at once. Who is seen changes slowly, and only
    /// a few do so at a time.
    void choose_levels(std::span<const Person> people, float seconds);
    void find_somebody(std::size_t index, std::span<const Person> people, const avatar::Vector3& viewer);
    [[nodiscard]] std::optional<avatar::Vector3> seen_by(std::size_t index,
                                                         const avatar::Vector3& viewer) const;

    std::map<PlayerId, Member> known_;
    std::vector<Member*> members_;
    /// The most that were in view of late.
    float in_view_ = 0.0F;
    float nearness_ = 1.0F;
    float sharpness_ = 1.0F;
    std::uint32_t frame_ = 0;
};

}  // namespace vw::client
