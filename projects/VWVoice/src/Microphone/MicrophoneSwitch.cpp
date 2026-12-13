#include <VWVoice/Microphone/MicrophoneSwitch.hpp>

namespace vw::voice {

std::optional<std::string_view> MicrophoneSwitch::press(const Moment& moment) {
    if (is_on_ || waits_for_permission_) {
        switch_off();
        return std::nullopt;
    }
    if (!moment.is_in_world) {
        return "Nobody can hear you while you are exploring on your own.";
    }
    if (!moment.keeps_private) {
        return "You cannot speak in this world: strangers on the internet could listen, as the "
               "connection is not encrypted.";
    }
    if (moment.permission == Permission::Refused) {
        return "The app may not use your microphone. You can change that in the Settings of "
               "your headset, under Apps.";
    }
    is_on_ = moment.permission == Permission::Granted;
    waits_for_permission_ = !is_on_;
    return std::nullopt;
}

void MicrophoneSwitch::follow(const Moment& moment) {
    if (!moment.is_in_world || !moment.keeps_private) {
        switch_off();
    } else if (waits_for_permission_ && moment.permission != Permission::NotAsked) {
        waits_for_permission_ = false;
        is_on_ = moment.permission == Permission::Granted;
    }
}

}  // namespace vw::voice
