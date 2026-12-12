#include <VWClient/Debug/MotionLog.hpp>

#import <Foundation/Foundation.h>
#import <QuartzCore/QuartzCore.h>

namespace vw::client {

MotionLog::MotionLog(HandReader& hands) : hands_(hands) {
    if (![NSUserDefaults.standardUserDefaults boolForKey:@"LogMotion"]) {
        return;
    }
    NSURL* folder = [NSFileManager.defaultManager URLsForDirectory:NSDocumentDirectory
                                                         inDomains:NSUserDomainMask]
                        .firstObject;
    file_.reset(std::fopen([folder URLByAppendingPathComponent:@"motion.csv"].fileSystemRepresentation,
                           "w"));
    if (file_) {
        std::fputs("started_at,shown_at,seconds,head_x,head_z,head_yaw,hand,hand_x,hand_z,"
                   "right,forward,room_x,room_height,room_z,room_yaw,neck,left_hand,right_hand,hands_seen_at,jumps,own_metres_up,"
                   "view_height\n",
                   file_.get());
    }
}

void MotionLog::write(double shown_at, float seconds, const PlayerStance& head,
                      const BodyHeights& body, const WalkInput& input, const RoomPlacement& room,
                      float view_height) {
    if (!file_) {
        return;
    }
    const auto hand = hands_.held().walking.value_or(Pinch{});
    std::fprintf(file_.get(),
                 "%.5f,%.5f,%.5f,%.4f,%.4f,%.4f,%u,%.4f,%.4f,%.4f,%.4f,%.5f,%.5f,%.5f,%.4f,%.4f,%.4f,%.4f,%.5f,%d,%.4f,%.5f\n",
                 CACurrentMediaTime(), shown_at, seconds, head.x, head.z, head.yaw, hand.number,
                 hand.x, hand.z, input.right, input.forward, room.x(), room.height(), room.z(),
                 room.yaw(), body.neck.value_or(0.0F), body.left_hand.value_or(0.0F),
                 body.right_hand.value_or(0.0F), body.hand_seconds, input.jump.jumps ? 1 : 0,
                 input.jump.own_metres_up, view_height);
}

}  // namespace vw::client
