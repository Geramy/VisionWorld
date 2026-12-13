#pragma once

#include <VWPhysics/Bodies/BodyTable.hpp>
#include <VWPhysics/Core/Symmetric3.hpp>
#include <VWPhysics/Registry/PartList.hpp>
#include <VWPhysics/Stages/Share.hpp>
#include <VWPhysics/Stages/StageId.hpp>

#include <algorithm>
#include <array>
#include <cstddef>
#include <cstdint>
#include <span>

namespace vw::physics {

/// Asks all registered gravity and forces what they do to the things that are awake. A unit
/// is a thing.
template <Part... Parts>
struct ForcesJob {
    static constexpr StageId kStage = StageId::Forces;
    static constexpr Agreement kAgreement = Agreement::SameBytes;

    const PartList<Parts...>& parts;
    std::span<const std::uint32_t> slots;
    const BodyTable& table;
    std::span<Gain> gains;

    [[nodiscard]] std::size_t units() const { return slots.size(); }

    void work(const Share& share) const {
        for (auto first = share.first; first < share.last; first += kTogether) {
            work_on(slots.subspan(first, std::min(kTogether, share.last - first)));
        }
    }

private:
    static constexpr std::size_t kTogether = 64;
    static constexpr bool kHasForces = (ForcePart<Parts> || ...);

    void work_on(std::span<const std::uint32_t> some) const {
        std::array<globe::Vector, kTogether> from_centre;
        std::array<globe::Vector, kTogether> pulls{};
        for (std::size_t i = 0; i < some.size(); ++i) {
            from_centre[i] = table.stands[some[i]].place.from_centre();
        }
        parts.each([&]<typename T>(const T& part) {
            if constexpr (GravityPart<T>) {
                part.pull_all(std::span{from_centre}.first(some.size()),
                              std::span{pulls}.first(some.size()));
            }
        });
        for (std::size_t i = 0; i < some.size(); ++i) {
            const bool is_free = table.bodies[some[i]].is_free();
            gains[some[i]] = {is_free ? Real3::from(pulls[i]) : Real3{}, {}};
        }
        if constexpr (kHasForces) {
            push(some);
        }
    }

    void push(std::span<const std::uint32_t> some) const {
        std::array<BodyView, kTogether> views;
        std::array<Push, kTogether> pushes{};
        for (std::size_t i = 0; i < some.size(); ++i) {
            views[i] = table.view(some[i]);
        }
        parts.each([&]<typename T>(const T& part) {
            if constexpr (ForcePart<T>) {
                part.push_all(std::span{views}.first(some.size()),
                              std::span{pushes}.first(some.size()));
            }
        });
        for (std::size_t i = 0; i < some.size(); ++i) {
            const auto& body = table.bodies[some[i]];
            const auto ease = Symmetric3::turned(body.ease, table.stands[some[i]].turn);
            gains[some[i]].speed += pushes[i].force * body.lightness;
            gains[some[i]].spin += ease.apply(pushes[i].torque);
            gains[some[i]].is_pushed =
                !(pushes[i].force == Real3{}) || !(pushes[i].torque == Real3{});
        }
    }
};

}  // namespace vw::physics
