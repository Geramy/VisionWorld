#pragma once

#include <VWClientCore/Movement/Ray.hpp>
#include <VWClientCore/Options/BoardFit.hpp>

#include <cstddef>
#include <optional>

namespace vw::client {

/// The size of the picture with the options, in points: a title, and below it the rows.
struct OptionLook {
    static constexpr float kWidth = 320.0F;
    static constexpr float kTitle = 64.0F;
    static constexpr float kRow = 60.0F;
    static constexpr float kGap = 8.0F;

    [[nodiscard]] static constexpr float height(std::size_t rows) {
        return kTitle + static_cast<float>(rows) * (kRow + kGap);
    }
};

/// A flat rectangle in the player's room, in metres.
struct Panel {
    wire::Vec3 centre;
    /// From the centre to the edges, at right angles.
    wire::Vec3 right;
    wire::Vec3 up;
};

/// Where the options hang: beside what the player looked at, upright and facing them.
class OptionBoard {
public:
    enum class Side { Right, Left };

    /// `look` is from the eyes to the middle of the thing, which is `metres_away` and
    /// reaches `half_width` to each side, in metres.
    OptionBoard(const Ray& look, float metres_away, float half_width, Side side,
                std::size_t rows, const BoardFit& fit = {});

    [[nodiscard]] const Panel& panel() const { return panel_; }
    [[nodiscard]] std::size_t rows() const { return rows_; }
    [[nodiscard]] Panel row(std::size_t index) const;
    /// The height of all of it, in the points of OptionLook.
    [[nodiscard]] float height_in_points() const { return OptionLook::height(rows_); }

    /// The row that someone looks at. Eyes do not aim exactly, so a little beside counts.
    [[nodiscard]] std::optional<std::size_t> row_at(const Ray& look) const;

private:
    [[nodiscard]] float from_top(std::size_t row) const;

    Panel panel_;
    std::size_t rows_;
};

}  // namespace vw::client
