#include <VWClientCore/Options/OptionPress.hpp>

#include <algorithm>
#include <cmath>

namespace vw::client {

void OptionPress::begin(const PinchClaims& pinches) {
    pinch_.reset();
    is_dragging_ = false;
    for (const auto& held : {pinches.unclaimed(), pinches.claimed()}) {
        for (const auto& pinch : {held.walking, held.other}) {
            newest_ = std::max(newest_, pinch ? pinch->number : 0);
        }
    }
}

OptionPress::Result OptionPress::update(PinchClaims& pinches, const OptionBoard& board) {
    // A hand that moves farther changed its mind.
    constexpr float kStillMetres = 0.04F;
    if (pinch_) {
        const auto& held = pinches.claimed();
        for (const auto& now : {held.walking, held.other}) {
            if (now && now->number == pinch_->number) {
                if (is_dragging_) {
                    const wire::Vec3 delta{now->x - pinch_->x, now->y - pinch_->y,
                                           now->z - pinch_->z};
                    pinch_ = now;
                    return {.dragged = delta};
                }
                if (std::hypot(now->x - pinch_->x, now->y - pinch_->y, now->z - pinch_->z) >
                    kStillMetres) {
                    pinch_.reset();
                }
                return {};
            }
        }
        const bool was_dragging = is_dragging_;
        pinch_.reset();
        is_dragging_ = false;
        return was_dragging ? Result{} : Result{.chosen = row_};
    }
    // A copy, as claiming changes what is unclaimed.
    const auto held = pinches.unclaimed().clicking();
    for (const auto& pinch : {held.walking, held.other}) {
        if (!pinch || pinch->number <= newest_) {
            continue;
        }
        newest_ = pinch->number;
        if (pinch->ray && board.is_on_title(*pinch->ray)) {
            pinches.claim(pinch->number, "moving options");
            pinch_ = pinch;
            is_dragging_ = true;
            return {};
        }
        const auto row = pinch->ray ? board.row_at(*pinch->ray) : std::nullopt;
        if (!row) {
            return {.is_beside = true};
        }
        pinches.claim(pinch->number, "an option");
        pinch_ = pinch;
        row_ = *row;
        is_dragging_ = false;
        return {};
    }
    return {};
}

}  // namespace vw::client
