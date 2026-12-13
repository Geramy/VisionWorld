#include <VWPhysics/Ground/GroundShelf.hpp>

#include <algorithm>
#include <cmath>

namespace vw::physics {
namespace {

constexpr auto kSize = static_cast<std::int64_t>(GroundWindow::kCells);
constexpr auto kPieceCells = static_cast<std::int64_t>(globe::PieceId::kCells);

/// Windows in the order of the pieces, each once.
class Found {
public:
    void clear() { windows_.clear(); }
    void add(const globe::PieceId& piece, std::int64_t column, std::int64_t row) {
        const auto first = [](std::int64_t cell) {
            const auto inside = std::clamp<std::int64_t>(cell, 0, kPieceCells - 1);
            return static_cast<std::uint32_t>(inside / kSize * kSize);
        };
        const GroundWindow window{piece, first(column), first(row)};
        if (std::ranges::find(windows_, window) == windows_.end()) {
            windows_.push_back(window);
        }
    }
    [[nodiscard]] std::span<const GroundWindow> sorted() {
        std::ranges::sort(windows_, {}, [](const GroundWindow& window) {
            return std::tuple{window.piece, window.column, window.row};
        });
        return windows_;
    }

private:
    std::vector<GroundWindow> windows_;
};

}  // namespace

std::span<const GroundWindow> GroundShelf::windows_around(const globe::Place& place,
                                                          float metres) {
    constexpr double kSmallestCell = 0.7;
    thread_local Found found;
    found.clear();
    const auto piece =
        globe::PieceId::containing(place.from_centre(), globe::PieceId::kFinest);
    const auto spot = piece.spot_of(place.from_centre());
    const auto cells = static_cast<double>(metres) / kSmallestCell;
    const auto whole = [](double cell) { return static_cast<std::int64_t>(std::floor(cell)); };
    const auto first_column = whole(spot.column - cells);
    const auto last_column = whole(spot.column + cells);
    const auto first_row = whole(spot.row - cells);
    const auto last_row = whole(spot.row + cells);

    if (first_column >= 0 && first_row >= 0 && last_column < kPieceCells &&
        last_row < kPieceCells) {
        for (auto row = first_row / kSize; row <= last_row / kSize; ++row) {
            for (auto column = first_column / kSize; column <= last_column / kSize; ++column) {
                found.add(piece, column * kSize, row * kSize);
            }
        }
        return found.sorted();
    }
    // At a side of the piece. The cells beyond it may lie askew, so it is asked cell by cell.
    for (auto row = first_row; row <= last_row; ++row) {
        for (auto column = first_column; column <= last_column; ++column) {
            const bool is_inside =
                column >= 0 && row >= 0 && column < kPieceCells && row < kPieceCells;
            if (is_inside) {
                found.add(piece, column, row);
                continue;
            }
            const auto direction = piece.direction_at(globe::PieceId::Spot{
                static_cast<double>(column) + 0.5, static_cast<double>(row) + 0.5});
            const auto beyond = globe::PieceId::containing(direction, globe::PieceId::kFinest);
            const auto there = beyond.spot_of(direction);
            found.add(beyond, whole(there.column), whole(there.row));
        }
    }
    return found.sorted();
}

bool GroundShelf::is_known(std::uint32_t slot) const {
    const auto& seat = seats_[slot];
    for (std::uint32_t i = 0; i < seat.count; ++i) {
        if (!patches_[seat.patches[i]]->is_known) {
            return false;
        }
    }
    return true;
}

void GroundShelf::next_step(std::uint32_t slots) {
    if (seats_.size() < slots) {
        seats_.resize(slots);
    }
    ++now_;
    constexpr std::uint64_t kCleanEvery = 600;
    if (now_ % kCleanEvery == 0) {
        remove_if([this](const GroundPatch&, std::uint32_t i) {
            return used_[i] + kCleanEvery < now_;
        });
    }
}

void GroundShelf::forget_seat(std::uint32_t slot) {
    if (slot < seats_.size()) {
        seats_[slot].is_valid = false;
    }
}

void GroundShelf::forget_seats() {
    for (auto& seat : seats_) {
        seat.is_valid = false;
    }
}

void GroundShelf::forget(const globe::PieceId& piece) {
    remove_if([&piece](const GroundPatch& patch, std::uint32_t) {
        return patch.window.piece == piece;
    });
    forget_seats();
}

std::uint32_t GroundShelf::place_for(const GroundPatch& patch) {
    if (free_.empty()) {
        patches_.push_back(std::make_unique<GroundPatch>(patch));
        used_.push_back(now_);
        return static_cast<std::uint32_t>(patches_.size() - 1);
    }
    const auto i = free_.back();
    free_.pop_back();
    patches_[i] = std::make_unique<GroundPatch>(patch);
    used_[i] = now_;
    return i;
}

template <typename Leaves>
void GroundShelf::remove_if(Leaves&& leaves) {
    std::erase_if(book_, [&](const auto& entry) {
        const auto i = entry.second;
        if (!leaves(*patches_[i], i)) {
            return false;
        }
        patches_[i].reset();
        free_.push_back(i);
        return true;
    });
}

}  // namespace vw::physics
