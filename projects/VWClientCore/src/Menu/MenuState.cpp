#include <VWClientCore/Menu/MenuState.hpp>

#include <algorithm>

namespace vw::client {

void MenuState::enter_world() {
    if (!is_in_world_) {
        is_in_world_ = true;
        start_over(false);
    }
}

void MenuState::leave_world() {
    if (is_in_world_) {
        is_in_world_ = false;
        start_over(false);
    }
}

void MenuState::toggle() {
    if (is_in_world_) {
        start_over(!is_open_);
    }
}

void MenuState::close() {
    start_over(false);
}

void MenuState::press(const std::string& page) {
    const auto& seen = trail_.empty() ? std::string{} : trail_.back();
    if (is_open_ && (page == pressed_ || page == seen)) {
        close();
    } else {
        open(page);
    }
}

void MenuState::open(const std::string& page) {
    if (!is_in_world_ || !knows(page)) {
        return;
    }
    start_over(true);
    pressed_ = page;
    if (!page.empty()) {
        trail_.push_back(page);
    }
}

bool MenuState::knows(const std::string& page) const {
    return page.empty() || std::ranges::find(known_, page) != known_.end();
}

void MenuState::show(const std::vector<std::string>& trail) {
    trail_.clear();
    for (const auto& page : trail) {
        if (page.empty() || !knows(page)) {
            continue;
        }
        trail_.erase(std::ranges::find(trail_, page), trail_.end());
        trail_.push_back(page);
    }
}

void MenuState::start_over(bool is_open) {
    is_open_ = is_open;
    trail_.clear();
    pressed_.clear();
}

}  // namespace vw::client
