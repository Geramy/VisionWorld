#pragma once

#include <VWPhysics/Registry/IPart.hpp>
#include <VWShared/Globe/Vector.hpp>

#include <concepts>
#include <cstddef>
#include <span>

namespace vw::physics {

/// CRTP base of what pulls at things. Everything registered adds up. Derived provides:
///   static constexpr PartId kId;
/// and one of these, in m/s^2:
///   globe::Vector do_pull_at(const globe::Vector& from_centre) const;
///   void do_pull_all(std::span<const globe::Vector> from_centre,
///                    std::span<globe::Vector> pulls) const;   // adds to what is there
/// Several threads ask at the same time, in ranges of any size.
/// Use sums, products, quotients and square roots only, so that all processors agree.
template <typename Derived>
class IGravity : public IPart<Derived> {
public:
    void pull_all(std::span<const globe::Vector> from_centre,
                  std::span<globe::Vector> pulls) const {
        if constexpr (requires { this->self().do_pull_all(from_centre, pulls); }) {
            this->self().do_pull_all(from_centre, pulls);
        } else {
            for (std::size_t i = 0; i < from_centre.size(); ++i) {
                pulls[i] = pulls[i] + this->self().do_pull_at(from_centre[i]);
            }
        }
    }
};

template <typename T>
concept GravityPart = std::derived_from<T, IGravity<T>> && requires {
    { T::id() } -> std::same_as<PartId>;
};

}  // namespace vw::physics
