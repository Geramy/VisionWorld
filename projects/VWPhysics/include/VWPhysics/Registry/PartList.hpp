#pragma once

#include <VWPhysics/Registry/IForce.hpp>
#include <VWPhysics/Registry/IGravity.hpp>
#include <VWPhysics/Registry/IGround.hpp>
#include <VWPhysics/Registry/IListener.hpp>
#include <VWPhysics/Registry/ITouchFilter.hpp>

#include <array>
#include <cstddef>
#include <tuple>
#include <utility>

namespace vw::physics {

/// Whatever a game may register as code.
template <typename T>
concept Part =
    GravityPart<T> || GroundPart<T> || ForcePart<T> || FilterPart<T> || ListenerPart<T>;

/// The registered parts. Their turn comes by their numbers, whatever order they are named in,
/// so that server and headset do the same.
template <Part... Parts>
class PartList {
public:
    explicit PartList(Parts... parts) : parts_(std::move(parts)...) {}

    template <typename T>
    [[nodiscard]] T& get() { return std::get<T>(parts_); }
    template <typename T>
    [[nodiscard]] const T& get() const { return std::get<T>(parts_); }

    /// Puts another part in the place of `T`, so that the world can be given its land after
    /// it is made.
    template <typename T>
    void set(T part) {
        std::get<T>(parts_) = std::move(part);
    }

    /// Calls `use(part)` for every part, lowest number first.
    template <typename Use>
    void each(Use&& use) {
        in_order(use, std::index_sequence_for<Parts...>{});
    }

    template <typename Use>
    void each(Use&& use) const {
        in_order(use, std::index_sequence_for<Parts...>{});
    }

private:
    static constexpr std::size_t kCount = sizeof...(Parts);
    static constexpr std::array<PartId, kCount> kIds{Parts::id()...};

    static consteval bool are_unique() {
        for (std::size_t i = 0; i < kCount; ++i) {
            for (std::size_t j = i + 1; j < kCount; ++j) {
                if (kIds[i] == kIds[j]) {
                    return false;
                }
            }
        }
        return true;
    }
    static_assert(are_unique(), "every registered part needs a number of its own");

    static consteval std::array<std::size_t, kCount> sorted() {
        std::array<std::size_t, kCount> order{};
        for (std::size_t i = 0; i < kCount; ++i) {
            std::size_t place = 0;
            for (std::size_t j = 0; j < kCount; ++j) {
                place += kIds[j] < kIds[i] ? 1 : 0;
            }
            order[place] = i;
        }
        return order;
    }
    static constexpr std::array<std::size_t, kCount> kOrder = sorted();

    template <typename Use, std::size_t... Turn>
    void in_order(Use& use, std::index_sequence<Turn...>) {
        (use(std::get<kOrder[Turn]>(parts_)), ...);
    }

    template <typename Use, std::size_t... Turn>
    void in_order(Use& use, std::index_sequence<Turn...>) const {
        (use(std::get<kOrder[Turn]>(parts_)), ...);
    }

    std::tuple<Parts...> parts_;
};

}  // namespace vw::physics
