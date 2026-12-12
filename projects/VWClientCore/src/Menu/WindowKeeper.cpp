#include <VWClientCore/Menu/WindowKeeper.hpp>

#include <utility>

namespace vw::client {

WindowStep WindowKeeper::next(const Scene& scene, double now) {
    const bool needs_window = !scene.is_in_world || scene.is_menu_open;
    const auto wanted = needs_window == scene.has_window ? WindowStep::None
                        : needs_window                   ? WindowStep::Open
                                                         : WindowStep::Close;
    const bool has_just_started = !std::exchange(was_in_world_, scene.is_in_world);
    if (wanted != std::exchange(wanted_, wanted)) {
        const bool may_come_by_itself = wanted == WindowStep::Open && has_just_started;
        ask_at_ = now + (may_come_by_itself ? kPatienceSeconds : 0.0);
    }
    if (wanted == WindowStep::None || now < ask_at_) {
        return WindowStep::None;
    }
    ask_at_ = now + kRetrySeconds;
    return wanted;
}

}  // namespace vw::client
