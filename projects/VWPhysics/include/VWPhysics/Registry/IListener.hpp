#pragma once

#include <VWPhysics/Registry/Events.hpp>
#include <VWPhysics/Registry/IPart.hpp>

#include <concepts>

namespace vw::physics {

/// CRTP base of whoever wants to know what happened. Derived provides:
///   static constexpr PartId kId;
///   void do_hear(const Hit& hit);          // and the same for any other event it wants
/// All events come after the step, in an order that is the same on every machine: by the
/// numbers of the things, never in the middle of the work.
template <typename Derived>
class IListener : public IPart<Derived> {
public:
    template <typename Event>
    static constexpr bool kHears = requires(Derived& listener, const Event& event) {
        listener.do_hear(event);
    };

    template <typename Event>
    void hear(const Event& event) {
        if constexpr (kHears<Event>) {
            this->self().do_hear(event);
        }
    }
};

template <typename T>
concept ListenerPart = std::derived_from<T, IListener<T>> && requires {
    { T::id() } -> std::same_as<PartId>;
};

}  // namespace vw::physics
