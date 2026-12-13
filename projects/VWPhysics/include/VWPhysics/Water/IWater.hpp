#pragma once

#include <VWPhysics/Registry/IForce.hpp>
#include <VWPhysics/Water/Floating.hpp>
#include <VWPhysics/World/Settings.hpp>
#include <VWShared/Globe/Place.hpp>

#include <optional>

namespace vw::physics {

/// CRTP base of what knows the water of a world. Derived provides:
///   static constexpr PartId kId;
///   std::optional<WaterHere> do_water_at(const globe::Place& place) const;
/// Empty where there is none. Several threads ask at the same time.
template <typename Derived>
class IWater : public IForce<Derived> {
public:
    [[nodiscard]] std::optional<WaterHere> water_at(const globe::Place& place) const {
        return this->self().do_water_at(place);
    }

private:
    friend class IForce<Derived>;

    [[nodiscard]] Push do_push(const BodyView& body) const {
        if (const auto water = water_at(body.place)) {
            return Floating::push(body, *water, Settings{}.step_seconds);
        }
        return {};
    }
};

}  // namespace vw::physics
