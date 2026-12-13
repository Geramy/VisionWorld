#pragma once

#include <VWPhysics/Bodies/BodyView.hpp>
#include <VWPhysics/Registry/IPart.hpp>

#include <concepts>
#include <cstddef>
#include <span>

namespace vw::physics {

/// What a force does to one thing during the next step.
struct Push {
    /// Newton, at the middle of the mass.
    Real3 force;
    /// Newton metres.
    Real3 torque;
};

/// CRTP base of what moves things from afar: wind, water, the lift of wings. Derived provides:
///   static constexpr PartId kId;
/// and one of these:
///   Push do_push(const BodyView& body) const;
///   void do_push_all(std::span<const BodyView> bodies, std::span<Push> pushes) const;
/// Asked before each step for every thing that is awake, in the order of the parts' numbers.
/// do_push_all adds to pushes[i] what it does to bodies[i]. Several threads ask at the same
/// time for different bodies, in ranges of any size, so nothing may depend on the range.
template <typename Derived>
class IForce : public IPart<Derived> {
public:
    void push_all(std::span<const BodyView> bodies, std::span<Push> pushes) const {
        if constexpr (requires { this->self().do_push_all(bodies, pushes); }) {
            this->self().do_push_all(bodies, pushes);
        } else {
            for (std::size_t i = 0; i < bodies.size(); ++i) {
                const Push push = this->self().do_push(bodies[i]);
                pushes[i].force += push.force;
                pushes[i].torque += push.torque;
            }
        }
    }
};

template <typename T>
concept ForcePart = std::derived_from<T, IForce<T>> && requires {
    { T::id() } -> std::same_as<PartId>;
};

}  // namespace vw::physics
