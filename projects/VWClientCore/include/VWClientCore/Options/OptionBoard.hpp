#pragma once

#include <VWClientCore/Movement/Ray.hpp>
#include <VWClientCore/Options/BoardFit.hpp>

#include <cstddef>
#include <optional>

namespace vw::client {

/// The size of the picture with the options, in points: a title, below it the note, if any,
/// and then the rows.
struct OptionLook {
    static constexpr float kWidth = 320.0F;
    static constexpr float kTitle = 64.0F;
    static constexpr float kNote = 76.0F;
    static constexpr float kRow = 60.0F;
    /// Above the note and above each row.
    static constexpr float kGap = 8.0F;

    std::size_t rows = 0;
    bool has_note = false;

    /// From the top to the lower edge of the first `count` rows.
    [[nodiscard]] constexpr float down_to(std::size_t count) const {
        const auto note = has_note ? kGap + kNote : 0.0F;
        return kTitle + note + static_cast<float>(count) * (kRow + kGap);
    }
    [[nodiscard]] constexpr float height() const { return down_to(rows); }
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
                const OptionLook& shown, const BoardFit& fit = {});

    [[nodiscard]] const Panel& panel() const { return panel_; }
    [[nodiscard]] std::size_t rows() const { return shown_.rows; }
    [[nodiscard]] Panel row(std::size_t index) const;
    [[nodiscard]] const OptionLook& shown() const { return shown_; }

    /// The row that someone looks at. Eyes do not aim exactly, so a little beside counts.
    [[nodiscard]] std::optional<std::size_t> row_at(const Ray& look) const;
    /// True when the look hits the title bar at the top of the board (used to drag it).
    [[nodiscard]] bool is_on_title(const Ray& look) const;
    /// Shifts the board in the player's room; rows and hit targets follow.
    void move_by(const wire::Vec3& delta);

private:
    struct Hit {
        float beside_points = 0.0F;
        float down_points = 0.0F;
    };

    [[nodiscard]] std::optional<Hit> hit_of(const Ray& look) const;
    [[nodiscard]] float from_top(std::size_t row) const;

    Panel panel_;
    OptionLook shown_;
};

}  // namespace vw::client
