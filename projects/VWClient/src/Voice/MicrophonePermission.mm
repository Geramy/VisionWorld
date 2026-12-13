#include <VWClient/Voice/MicrophonePermission.hpp>

#import <AVFAudio/AVFAudio.h>

namespace vw::client {

voice::MicrophoneSwitch::Permission MicrophonePermission::now() {
    using Permission = voice::MicrophoneSwitch::Permission;
    switch (AVAudioApplication.sharedInstance.recordPermission) {
        case AVAudioApplicationRecordPermissionGranted: return Permission::Granted;
        case AVAudioApplicationRecordPermissionDenied: return Permission::Refused;
        case AVAudioApplicationRecordPermissionUndetermined: return Permission::NotAsked;
    }
    return Permission::Refused;
}

void MicrophonePermission::ask(std::function<void(bool is_allowed)> answer) {
    [AVAudioApplication requestRecordPermissionWithCompletionHandler:^(BOOL is_granted) {
        answer(is_granted);
    }];
}

}  // namespace vw::client
