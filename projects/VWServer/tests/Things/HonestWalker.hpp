#pragma once

#include <VWPhysics/Walking/Mover.hpp>
#include <VWShared/Avatar/Vector3.hpp>
#include <VWShared/Globe/Ball.hpp>
#include <VWShared/Movement/JumpArc.hpp>

#include <algorithm>
#include <cmath>
#include <random>

namespace vw::server {

/// Somebody with the usual app, which asks the physics before each step, and whose messages
/// get lost now and then.
class HonestWalker {
public:
    HonestWalker(const physics::WorldState& world, const avatar::Vector3& start)
        : world_(world), feet_(start) {}

    /// One frame in a thirtieth of a second.
    void step(std::mt19937& random, float speed) {
        std::uniform_real_distribution<float> any{-1.0F, 1.0F};
        heading_ += 0.25F * any(random);
        if (air_ < 0.0F && any(random) > 0.98F) {
            air_ = 0.0F;
            left_ = feet_.y;
        }
        physics::Mover mine{world_, {}, {0.0, 1.0, 0.0}};
        const physics::Real3 wanted{std::sin(heading_) * speed / 30.0F, 0.0F,
                                    std::cos(heading_) * speed / 30.0F};
        const auto gone = mine.allowed(place(), wanted);
        if (gone.length() < 0.5F * wanted.length()) {
            heading_ += 1.0F;
        }
        feet_ = feet_ + avatar::Vector3{gone.x, 0.0F, gone.z};
        const auto floor = mine.floor_at(place(), feet_.y);
        const auto ground = std::max(floor ? feet_.y + *floor : 0.0F, 0.0F);
        if (air_ >= 0.0F) {
            air_ += 1.0F / 30.0F;
            const auto wanted_height = left_ + JumpArc::height_at(air_, 1.0F);
            const auto rise = std::max(wanted_height - feet_.y, 0.0F);
            const auto room = rise > 0.0F ? mine.room_above(place(), rise) : 0.0F;
            left_ -= rise - room;
            feet_.y = std::max(ground, left_ + JumpArc::height_at(air_, 1.0F));
            if (feet_.y <= ground && air_ > 0.5F * JumpArc::seconds(1.0F)) {
                air_ = -1.0F;
            }
        } else {
            feet_.y = ground;
        }
    }

    [[nodiscard]] const avatar::Vector3& feet() const { return feet_; }
    [[nodiscard]] static globe::Place in_physics(const avatar::Vector3& place) {
        return globe::Place::at({place.x, globe::Ball::kRadiusMetres + double{place.y}, place.z});
    }

private:
    [[nodiscard]] globe::Place place() const { return in_physics(feet_); }

    const physics::WorldState& world_;
    avatar::Vector3 feet_;
    float heading_ = 0.0F;
    float air_ = -1.0F;
    float left_ = 0.0F;
};

}  // namespace vw::server
