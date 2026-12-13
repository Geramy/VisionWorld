#include <VWClientCore/Mesh/TriangleOrder.hpp>

#include <array>
#include <cmath>
#include <limits>
#include <iterator>
#include <optional>
#include <utility>

namespace vw::client {
namespace {

constexpr std::size_t kNowhere = std::numeric_limits<std::size_t>::max();

/// A point is worth more the later it was used, and the fewer triangles still need it, so
/// that none are left over alone.
class Worth {
public:
    Worth() {
        constexpr float kLastTriangle = 0.75F;
        constexpr auto kOthers = static_cast<float>(TriangleOrder::kRemembered - 3);
        for (std::size_t i = 0; i < by_place_.size(); ++i) {
            by_place_[i] = i < 3 ? kLastTriangle : std::pow(1.0F - static_cast<float>(i - 3) / kOthers, 1.5F);
        }
        for (std::size_t i = 1; i < by_need_.size(); ++i) {
            by_need_[i] = 2.0F / std::sqrt(static_cast<float>(i));
        }
    }

    [[nodiscard]] float of(std::size_t place, std::size_t needed_by) const {
        if (needed_by == 0) {
            return 0.0F;
        }
        return (place < by_place_.size() ? by_place_[place] : 0.0F) +
               by_need_[std::min(needed_by, by_need_.size() - 1)];
    }

private:
    std::array<float, TriangleOrder::kRemembered> by_place_{};
    std::array<float, 32> by_need_{};
};

/// The mesh while its triangles are taken out one by one.
class Pile {
public:
    explicit Pile(std::span<const std::uint32_t> corners)
        : corners_(corners),
          points_(corners.empty() ? 0 : std::ranges::max(corners) + std::size_t{1}),
          users_(corners.size()),
          worth_of_(corners.size() / 3),
          is_taken_(corners.size() / 3) {
        for (const auto point : corners) {
            ++points_[point].needed_by;
        }
        std::size_t first = 0;
        for (auto& point : points_) {
            point.first_user = first;
            first += std::exchange(point.needed_by, 0);
        }
        for (std::size_t i = 0; i < corners.size(); ++i) {
            auto& point = points_[corners[i]];
            users_[point.first_user + point.needed_by++] = i / 3;
        }
        for (auto& point : points_) {
            rate(point);
        }
    }

    [[nodiscard]] std::vector<std::uint32_t> take_all() {
        std::vector<std::uint32_t> order;
        order.reserve(corners_.size());
        while (const auto best = next()) {
            take(*best);
            std::ranges::copy(corners_.subspan(*best * 3, 3), std::back_inserter(order));
        }
        return order;
    }

private:
    struct Point {
        std::size_t first_user = 0;
        /// So many triangles that were not taken yet, from `first_user` on.
        std::size_t needed_by = 0;
        std::size_t place = kNowhere;
        float worth = 0.0F;
    };

    /// The best of those that share a point with the last ones, or else any.
    [[nodiscard]] std::optional<std::size_t> next() {
        std::optional<std::size_t> best;
        for (const auto at : remembered_) {
            for (const auto triangle : users_of(points_[at])) {
                best = !best || worth_of_[triangle] > worth_of_[*best] ? triangle : *best;
            }
        }
        if (!best) {
            while (first_left_ < is_taken_.size() && is_taken_[first_left_]) {
                ++first_left_;
            }
            best = first_left_ < is_taken_.size() ? std::optional{first_left_} : std::nullopt;
        }
        return best;
    }

    void take(std::size_t triangle) {
        is_taken_[triangle] = true;
        const auto own = corners_.subspan(triangle * 3, 3);
        std::vector<std::uint32_t> newest;
        for (const auto at : own) {
            auto& point = points_[at];
            const auto users = users_of(point);
            // A triangle may have the same point twice.
            if (const auto found = std::ranges::find(users, triangle); found != users.end()) {
                std::iter_swap(found, users.end() - 1);
                --point.needed_by;
            }
            if (std::ranges::find(newest, at) == newest.end()) {
                newest.push_back(at);
            }
        }
        std::ranges::copy_if(remembered_, std::back_inserter(newest),
                             [&](std::uint32_t at) { return std::ranges::find(own, at) == own.end(); });
        remembered_.swap(newest);
        for (std::size_t i = 0; i < remembered_.size(); ++i) {
            auto& point = points_[remembered_[i]];
            point.place = i < TriangleOrder::kRemembered ? i : kNowhere;
            rate(point);
        }
        remembered_.resize(std::min(remembered_.size(), TriangleOrder::kRemembered));
    }

    void rate(Point& point) {
        static const Worth kWorth;
        const auto change = kWorth.of(point.place, point.needed_by) - point.worth;
        point.worth += change;
        for (const auto triangle : users_of(point)) {
            worth_of_[triangle] += change;
        }
    }

    [[nodiscard]] std::span<std::size_t> users_of(const Point& point) {
        return std::span{users_}.subspan(point.first_user, point.needed_by);
    }

    std::span<const std::uint32_t> corners_;
    std::vector<Point> points_;
    /// The triangles of each point, one point after the other.
    std::vector<std::size_t> users_;
    std::vector<float> worth_of_;
    std::vector<bool> is_taken_;
    /// The last one first.
    std::vector<std::uint32_t> remembered_;
    std::size_t first_left_ = 0;
};

}  // namespace

std::vector<std::uint32_t> TriangleOrder::improved(std::span<const std::uint32_t> corners) {
    return Pile{corners}.take_all();
}

std::size_t TriangleOrder::worked_out(std::span<const std::uint32_t> corners) {
    // When each point was last worked out, counted in points.
    std::vector<std::size_t> last(corners.empty() ? 0 : std::ranges::max(corners) + std::size_t{1});
    std::size_t count = 0;
    for (const auto point : corners) {
        if (last[point] == 0 || count >= last[point] + kRemembered) {
            last[point] = ++count;
        }
    }
    return count;
}

}  // namespace vw::client
