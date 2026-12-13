#pragma once

#include <VWPhysics/Bodies/Body.hpp>
#include <VWPhysics/Core/Moving.hpp>
#include <VWPhysics/Ground/GroundPatch.hpp>

#include <array>
#include <cstddef>
#include <cstdint>
#include <map>
#include <memory>
#include <span>
#include <tuple>
#include <vector>

namespace vw::physics {

/// The land under the things, as far as somebody needs it. It can be worked out again, so it
/// belongs to no state that is kept or sent.
class GroundShelf {
public:
    /// The patches that one thing can reach, always in the same order.
    struct Seat {
        static constexpr std::size_t kMost = 16;

        std::array<std::uint32_t, kMost> patches{};
        std::uint32_t count = 0;
        bool is_valid = false;
        /// It stays right until the thing has moved further than `room`.
        globe::Place at;
        float room = 0.0F;
    };

    /// Finds the patches around a thing again when it has moved too far. `travel` is how far
    /// it can go in this step. `load(window, heights)` is asked for land that is new.
    template <typename Load>
    void seat_down(std::uint32_t slot, const globe::Place& place, float reach, float travel,
                   Load&& load) {
        auto& seat = seats_[slot];
        const auto gone = Real3::from(place - seat.at).length();
        if (!seat.is_valid || gone + travel > seat.room) {
            constexpr float kRoom = 1.0F;
            constexpr float kFurthest = 24.0F;
            seat.at = place;
            seat.room = kRoom + (travel < kFurthest ? travel : kFurthest);
            seat.count = 0;
            seat.is_valid = true;
            for (const auto& window : windows_around(place, reach + seat.room)) {
                if (seat.count < Seat::kMost) {
                    seat.patches[seat.count++] = find_or_load(window, load);
                }
            }
        }
        for (std::uint32_t i = 0; i < seat.count; ++i) {
            used_[seat.patches[i]] = now_;
        }
    }

    [[nodiscard]] const Seat& seat(std::uint32_t slot) const { return seats_[slot]; }
    [[nodiscard]] bool is_known(std::uint32_t slot) const;
    [[nodiscard]] const GroundPatch& patch(std::uint32_t i) const { return *patches_[i]; }

    /// Counts the steps and from time to time lets go of land where nothing is any more.
    void next_step(std::uint32_t slots);
    void forget_seat(std::uint32_t slot);
    void forget_seats();
    void forget(const globe::PieceId& piece);
    [[nodiscard]] std::size_t count() const { return book_.size(); }

    /// Tells patches next to each other apart.
    [[nodiscard]] static std::uint32_t number_of(const GroundWindow& window) {
        constexpr auto kSize = GroundWindow::kCells;
        return (window.column / kSize % 4) * 4 + window.row / kSize % 4;
    }
    /// All that lie within `metres`, in a fixed order.
    [[nodiscard]] static std::span<const GroundWindow> windows_around(const globe::Place& place,
                                                                      float metres);

private:
    using Key = std::tuple<globe::PieceId, std::uint32_t, std::uint32_t>;

    template <typename Load>
    [[nodiscard]] std::uint32_t find_or_load(const GroundWindow& window, Load&& load) {
        const Key key{window.piece, window.column, window.row};
        if (const auto known = book_.find(key); known != book_.end()) {
            return known->second;
        }
        std::array<float, GroundWindow::kCorners> heights{};
        const bool is_known = load(window, std::span<float, GroundWindow::kCorners>{heights});
        const auto i = place_for(GroundPatch::of(window, heights, is_known));
        book_.emplace(key, i);
        return i;
    }
    [[nodiscard]] std::uint32_t place_for(const GroundPatch& patch);
    template <typename Leaves>
    void remove_if(Leaves&& leaves);

    std::map<Key, std::uint32_t> book_;
    std::vector<std::unique_ptr<GroundPatch>> patches_;
    std::vector<std::uint64_t> used_;
    std::vector<std::uint32_t> free_;
    std::vector<Seat> seats_;
    std::uint64_t now_ = 0;
};

}  // namespace vw::physics
