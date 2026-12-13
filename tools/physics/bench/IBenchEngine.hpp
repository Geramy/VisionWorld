#pragma once

#include "Scene.hpp"

#include <concepts>
#include <cstddef>
#include <cstdlib>
#include <string>

namespace vw::bench {

/// 60 unless VW_STEPS_A_SECOND says otherwise, which only our own engine understands.
[[nodiscard]] inline int steps_a_second() {
    const auto* wanted = std::getenv("VW_STEPS_A_SECOND");
    return wanted != nullptr && std::atoi(wanted) > 0 ? std::atoi(wanted) : 60;
}

/// CRTP base of an engine that plays a scene. Derived is made from a scene and provides:
///   static constexpr const char* kName;
///   static std::string do_settings();          // what is not as delivered
///   void do_lead(std::size_t i, const globe::Place& place);   // after the next step
///   void do_step();                            // 1 / steps_a_second() s
///   globe::Place do_place(std::size_t i) const;
///   std::size_t do_awake() const;
///   std::string do_stages();                   // milliseconds since the last call, or empty
template <typename Derived>
class IBenchEngine {
public:
    [[nodiscard]] static std::string settings() { return Derived::do_settings(); }
    void lead(std::size_t i, const globe::Place& place) { self().do_lead(i, place); }
    void step() { self().do_step(); }
    [[nodiscard]] globe::Place place(std::size_t i) const { return self().do_place(i); }
    [[nodiscard]] std::size_t awake() const { return self().do_awake(); }
    [[nodiscard]] std::string stages() { return self().do_stages(); }

private:
    friend Derived;
    IBenchEngine() = default;
    [[nodiscard]] Derived& self() { return static_cast<Derived&>(*this); }
    [[nodiscard]] const Derived& self() const { return static_cast<const Derived&>(*this); }
};

template <typename T>
concept BenchEngine = std::derived_from<T, IBenchEngine<T>> && std::constructible_from<T, const Scene&>;

}  // namespace vw::bench
