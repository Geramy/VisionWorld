#include <VWClient/Menu/GrownRowDesk.hpp>

#include <VWClient/Debug/StartupLog.hpp>

#import <QuartzCore/QuartzCore.h>

#include <algorithm>
#include <utility>

namespace vw::client {

GrownRowDesk::GrownRowDesk(const MenuLink& menu)
    : link_(menu.grown_row), shown_(SideButtons::with(menu.pages)) {}

bool GrownRowDesk::look() {
    const bool hangs = CACurrentMediaTime() < link_->hangs_until;
    if (std::exchange(hangs_, hangs) != hangs) {
        StartupLog::write(hangs ? "Grown row on" : "Grown row off");
    }
    return hangs_;
}

void GrownRowDesk::tell(const HeadPose& head, std::span<const ButtonGroup::Place> places,
                        std::span<const ButtonLook> looks) {
    if (!link_->is_on) {
        return;
    }
    GrownRowLink::Row row{.eye = {head.x, head.y, head.z}, .buttons = {}};
    const auto count = std::min({places.size(), looks.size(), shown_.size()});
    for (std::size_t i = 0; i < count; ++i) {
        if (places[i]) {
            row.buttons.push_back({.disc = *places[i],
                                   .symbol = SideButtons::kAll[looks[i].number].symbol,
                                   .page = shown_[i].page,
                                   .count = looks[i].count});
        }
    }
    link_->row.publish(std::move(row));
}

}  // namespace vw::client
