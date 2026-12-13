#pragma once

#include <VWPhysics/Core/Handles.hpp>

namespace vw::physics {

/// What every registered part has: a number of its own, which decides when its turn comes.
template <typename Derived>
class IPart {
public:
    [[nodiscard]] static constexpr PartId id() { return Derived::kId; }

protected:
    [[nodiscard]] const Derived& self() const { return static_cast<const Derived&>(*this); }
    [[nodiscard]] Derived& self() { return static_cast<Derived&>(*this); }
};

}  // namespace vw::physics
