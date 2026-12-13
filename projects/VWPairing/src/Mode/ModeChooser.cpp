#include <VWPairing/Mode/ModeChooser.hpp>

namespace vw::pairing {

void ModeChooser::see(Glasses glasses, double now) {
    sighting_.see(glasses, now);
    settle(now);
}

void ModeChooser::permit(NetworkPermission permission) {
    permission_ = permission;
    if (permission == NetworkPermission::Refused && mode_ == PhoneMode::Looking) {
        mode_ = PhoneMode::Player;
    }
}

void ModeChooser::advance(double now) {
    sighting_.advance(now);
    settle(now);
}

void ModeChooser::hold(bool is_busy, double now) {
    is_busy_ = is_busy;
    settle(now);
}

void ModeChooser::play() {
    wants_to_play_ = true;
    mode_ = PhoneMode::Player;
}

void ModeChooser::pair(double now) {
    wants_to_play_ = false;
    see(Glasses::Own, now);
}

void ModeChooser::settle(double now) {
    const bool are_there = sighting_.glasses() == Glasses::Own;
    if (are_there && !were_there_) {
        wants_to_play_ = false;
    }
    were_there_ = are_there;
    if (sighting_.glasses() != Glasses::Unpaired) {
        has_declined_ = false;
    }
    if (is_busy_) {
        return;
    }
    if (are_there && !wants_to_play_) {
        mode_ = PhoneMode::Companion;
    } else if (mode_ != PhoneMode::Looking || now - started_at_ >= kLookFor) {
        mode_ = PhoneMode::Player;
    }
}

}  // namespace vw::pairing
