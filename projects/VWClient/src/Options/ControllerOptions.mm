#include <VWClient/Options/OptionsDesk.hpp>

#include <VWClient/Menu/SideMenu.hpp>
#include <VWClient/Waypoints/WaypointDesk.hpp>
#include <VWClientCore/Menu/ControllerFrame.hpp>

#include <utility>

namespace vw::client {

bool OptionsDesk::controller(const MenuLink& menu, SideMenu& toolbar, const WaypointDesk& waypoints,
                             const Scene& scene) {
    if (menu.is_open) {
        toolbar.lose_controller();
        while (menu.controller.take()) {}
        return true;
    }

    const auto owns_input = [&] { return has_controller() || toolbar.has_controller(); };
    return controller_took_frame(menu.controller, owns_input, [&](const auto command) {
        if (command == VWControllerWorldCommandTarget) {
            if (toolbar.has_controller()) {
                toolbar.controller(VWControllerWorldCommandBack, scene.buttons);
            }
            const auto before = pages_;
            const auto look = Ray::ahead_of(scene.head);
            const auto sign = waypoints.at(look);
            auto offer = sign ? Offer::of(*sign, scene, link_.options)
                              : Offer::of(look, scene, link_.options);
            show(std::move(offer), scene);
            if (pages_ != before) {
                selected_ = 0;
            }
            return true;
        } else if (has_controller()) {
            read_controller_row(command);
        } else {
            toolbar.controller(command, scene.buttons);
        }
        return command == VWControllerWorldCommandToolbar;
    });
}

void OptionsDesk::read_controller_row(VWControllerWorldCommand command) {
    switch (command) {
        case VWControllerWorldCommandUp:
            if (*selected_ > 0) { --*selected_; }
            break;
        case VWControllerWorldCommandDown:
        case VWControllerWorldCommandToolbar:
            if (*selected_ + 1 < open_->board.rows()) { ++*selected_; }
            break;
        case VWControllerWorldCommandAccept: {
            const auto page = open_->number;
            choose(*selected_);
            if (open_ && open_->number != page) { selected_ = 0; }
            break;
        }
        case VWControllerWorldCommandBack: close(); break;
        default: break;
    }
}

std::optional<std::size_t> OptionsDesk::selected_row() const {
    const auto pressed = press_.pressed();
    return pressed ? pressed : selected_;
}

}  // namespace vw::client
