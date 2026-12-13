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

void ModeChooser::choose(PhoneMode mode) {
    mode_ = mode;
    is_chosen_by_hand_ = true;
}

void ModeChooser::accept() {
    switch (offer()) {
        case PhoneOffer::ContinueOnGlasses:
            mode_ = PhoneMode::Companion;
            break;
        case PhoneOffer::ContinueOnPhone:
            mode_ = PhoneMode::Player;
            break;
        case PhoneOffer::PairGlasses:
        case PhoneOffer::None:
            break;
    }
}

void ModeChooser::decline() {
    declined_ = offer();
}

PhoneOffer ModeChooser::offer() const {
    const auto wanted = wanted_offer();
    return wanted == declined_ ? PhoneOffer::None : wanted;
}

PhoneOffer ModeChooser::wanted_offer() const {
    const auto glasses = sighting_.glasses();
    if (glasses == Glasses::Unpaired && mode_ != PhoneMode::Companion) {
        return PhoneOffer::PairGlasses;
    }
    if (is_chosen_by_hand_) {
        return PhoneOffer::None;
    }
    if (mode_ == PhoneMode::Player && glasses == Glasses::Own) {
        return PhoneOffer::ContinueOnGlasses;
    }
    if (mode_ == PhoneMode::Companion && glasses != Glasses::Own) {
        return PhoneOffer::ContinueOnPhone;
    }
    return PhoneOffer::None;
}

void ModeChooser::settle(double now) {
    if (mode_ == PhoneMode::Looking) {
        if (sighting_.glasses() == Glasses::Own) {
            mode_ = PhoneMode::Companion;
        } else if (now - started_at_ >= kLookFor) {
            mode_ = PhoneMode::Player;
        }
    }
    if (wanted_offer() != declined_) {
        declined_ = PhoneOffer::None;
    }
}

}  // namespace vw::pairing
