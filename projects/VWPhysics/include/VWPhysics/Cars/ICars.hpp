#pragma once

#include <VWPhysics/Cars/Driving.hpp>
#include <VWPhysics/Core/Moving.hpp>
#include <VWPhysics/World/Settings.hpp>
#include <VWShared/Globe/Place.hpp>

#include <cstddef>
#include <optional>

namespace vw::physics {

/// CRTP base of what knows the cars of a world. Derived provides:
///   static constexpr PartId kId;
///   const Car* do_car(const BodyCard& card) const;
///   std::optional<Road> do_road_below(const globe::Place& from, const Real3& way,
///                                     float metres, BodyId car) const;
/// do_car gives null for what is no car. do_road_below looks from a place along `way`, for so
/// many metres at most. Several threads ask at the same time. Push a car that is asleep by
/// nothing to wake it when somebody wants to drive.
template <typename Derived>
class ICars : public IForce<Derived> {
public:
    struct Car {
        CarMake make;
        CarWishes wishes{};
    };

private:
    friend class IForce<Derived>;

    [[nodiscard]] Push do_push(const BodyView& body) const {
        const Car* car = this->self().do_car(body.card);
        if (car == nullptr) {
            return {};
        }
        Driving::Roads roads;
        const auto down = body.turn.apply({0.0F, -1.0F, 0.0F});
        for (std::size_t i = 0; i < car->make.wheel_count; ++i) {
            const auto& wheel = car->make.wheels[i];
            const auto from = moved_on(body.place, body.turn.apply(wheel.at));
            roads[i] = this->self().do_road_below(from, down, car->make.travel + wheel.radius,
                                                  body.card.body);
        }
        return Driving{body, car->make, car->wishes, Real3::from(body.place.up()),
                       Settings{}.step_seconds}.push(roads);
    }
};

}  // namespace vw::physics
