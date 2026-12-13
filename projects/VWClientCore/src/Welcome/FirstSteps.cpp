#include <VWClientCore/Welcome/FirstSteps.hpp>

namespace vw::client {

void FirstSteps::advance(float metres_walked, bool is_menu_open, double now) {
    if (wants_to_begin_) {
        *this = {};
        metres_before_ = metres_walked;
        go_to(Step::Walk, now);
    }
    knows_menu_ = knows_menu_ || is_menu_open;
    const auto seconds = now - since_;
    switch (step_) {
        case Step::None: break;
        case Step::Walk:
            if (metres_walked - metres_before_ >= kMetres) {
                go_to(knows_menu_ ? Step::Done : Step::OpenMenu, now);
            } else if (seconds > kPatience) {
                go_to(knows_menu_ ? Step::None : Step::OpenMenu, now);
            }
            break;
        case Step::OpenMenu:
            if (knows_menu_) {
                // With the menu in front of them they do not see it.
                if (!is_menu_open) {
                    go_to(Step::Done, now);
                }
            } else if (seconds > kPatience) {
                go_to(Step::None, now);
            }
            break;
        case Step::Done:
            if (seconds > kFarewell) {
                go_to(Step::None, now);
            }
            break;
    }
}

void FirstSteps::go_to(Step step, double now) {
    step_ = step;
    since_ = now;
}

}  // namespace vw::client
