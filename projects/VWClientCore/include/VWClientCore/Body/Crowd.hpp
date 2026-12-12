#pragma once

#include <VWClientCore/Body/BodyMotion.hpp>
#include <VWClientCore/Body/DetailLevel.hpp>
#include <VWShared/Core/Ids.hpp>

#include <map>
#include <span>
#include <vector>

namespace vw::client {

/// Moves everybody who is in view, and lets them look at each other and at the player.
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
    };

    /// `people` are sorted by `metres_away`, and `viewer` is where the player's eyes are.
    template <typename Ground>
    void advance(std::span<const Person> people, const avatar::Vector3& viewer,
                 const IGround<Ground>& ground, float seconds) {
        meet(people, viewer);
        for (std::size_t i = 0; i < people.size(); ++i) {
            const auto& person = people[i];
            members_[i]->motion.advance({person.place, person.metres_up, seen_by(i, viewer), seconds}, ground);
        }
    }

    /// In the order of the people in the last advance().
    [[nodiscard]] const avatar::BodyPose& pose(std::size_t index) const {
        return members_[index]->motion.pose();
    }
    [[nodiscard]] DetailLevel::Number level(std::size_t index) const { return members_[index]->level; }

private:
    struct Member {
        BodyMotion motion;
        const BodyShape* shape;
        DetailLevel::Number level = 0;
        /// Whom they might look at: someone, or the player themselves for a 0.
        PlayerId near{};
        bool is_near_somebody = false;
        avatar::Vector3 eyes{};
        std::uint32_t last_seen = 0;
    };

    void meet(std::span<const Person> people, const avatar::Vector3& viewer);
    void find_somebody(std::size_t index, std::span<const Person> people, const avatar::Vector3& viewer);
    [[nodiscard]] std::optional<avatar::Vector3> seen_by(std::size_t index,
                                                         const avatar::Vector3& viewer) const;

    std::map<PlayerId, Member> known_;
    std::vector<Member*> members_;
    std::uint32_t frame_ = 0;
};

}  // namespace vw::client
