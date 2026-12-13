#pragma once

#include <VWPhysics/Stages/Share.hpp>
#include <VWPhysics/Stages/StepBoard.hpp>

#include <algorithm>
#include <cstddef>
#include <cstdint>

namespace vw::physics {

/// One thread of a team that does a job together. All of them run the same code and call
/// share() for the same steps in the same order. Who comes late finds the first steps done.
class Seat {
public:
    /// Alone.
    Seat() = default;
    Seat(StepBoard& board, std::size_t team) : board_(&board), team_(team) {}

    /// Calls `work(share)` for pieces of `all`, none of them smaller than `fewest` unless it
    /// is the last, and returns when the whole team has done all of it.
    template <typename Work>
    void share(const Share& all, std::size_t fewest, Work&& work) {
        if (board_ == nullptr) {
            work(all);
            return;
        }
        // Somewhat more pieces than threads, because some threads get fewer.
        constexpr std::size_t kPiecesEach = 2;
        const auto size = std::max((all.size() + team_ * kPiecesEach - 1) / (team_ * kPiecesEach),
                                   std::max<std::size_t>(fewest, 1));
        const auto pieces =
            static_cast<std::uint32_t>(std::max<std::size_t>((all.size() + size - 1) / size, 1));
        for (std::uint32_t piece = 0; board_->take(step_, pieces, piece);) {
            const auto first = all.first + piece * size;
            work(Share{first, std::min(first + size, all.last)});
            board_->finish_piece(step_, pieces);
        }
        board_->wait_for(step_);
        ++step_;
    }

    /// For what only one can do.
    template <typename Work>
    void by_one(Work&& work) {
        share({0, 1}, 1, [&work](const Share&) { work(); });
    }

private:
    StepBoard* board_ = nullptr;
    std::size_t team_ = 1;
    std::uint32_t step_ = 0;
};

}  // namespace vw::physics
