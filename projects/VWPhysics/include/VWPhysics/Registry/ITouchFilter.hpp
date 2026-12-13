#pragma once

#include <VWPhysics/Registry/BodyCard.hpp>
#include <VWPhysics/Registry/IPart.hpp>

#include <concepts>

namespace vw::physics {

/// CRTP base of rules about who touches whom, such as the rights on land. Two things touch
/// only when every filter lets them. Derived provides:
///   static constexpr PartId kId;
///   bool do_may_touch(const BodyCard& a, const BodyCard& b) const;
/// Asked when two things come near each other, not in every step. After a rule changed,
/// call PhysicsWorld::ask_again().
template <typename Derived>
class ITouchFilter : public IPart<Derived> {
public:
    [[nodiscard]] bool may_touch(const BodyCard& a, const BodyCard& b) const {
        return this->self().do_may_touch(a, b);
    }
};

template <typename T>
concept FilterPart = std::derived_from<T, ITouchFilter<T>> && requires {
    { T::id() } -> std::same_as<PartId>;
};

}  // namespace vw::physics
