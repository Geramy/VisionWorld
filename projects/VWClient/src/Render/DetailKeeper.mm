#include <VWClient/Render/DetailKeeper.hpp>

#include <VWClient/Debug/StartupLog.hpp>
#include <VWClient/Graphics/GraphicsSettings.hpp>
#include <VWClient/Graphics/LatePictures.hpp>

#import <Foundation/Foundation.h>

#include <utility>

namespace vw::client {

DetailKeeper::DetailKeeper() {
    NSString* wish = [NSUserDefaults.standardUserDefaults stringForKey:@"FineDetails"];
    choice_ = [wish isEqualToString:@"always"]  ? Choice::Always
              : [wish isEqualToString:@"never"] ? Choice::Never
                                                : Choice::ByTime;
    has_time_ = choice_ != Choice::Never;
    LatePictures::note(false);
}

void DetailKeeper::watch(id<MTLCommandBuffer> commands, double deadline) const {
    if (choice_ != Choice::ByTime) {
        return;
    }
    const auto shared = shared_;
    [commands addCompletedHandler:^(id<MTLCommandBuffer> done) {
      const std::lock_guard lock{shared->mutex};
      shared->time.add_picture(done.GPUEndTime - done.GPUStartTime, deadline - done.GPUEndTime);
    }];
}

void DetailKeeper::follow(double shown_at) {
    if (choice_ != Choice::ByTime) {
        return;
    }
    const std::lock_guard lock{shared_->mutex};
    shared_->time.add_frame(shown_at);
    const bool is_own = GraphicsSettings::is_own();
    LatePictures::note(is_own && shared_->time.is_short());
    const bool had_time = std::exchange(has_time_, is_own || !shared_->time.is_short());
    if (had_time != has_time_) {
        StartupLog::write(has_time_ ? "Time again for fine details" : "No time for fine details");
    }
}

}  // namespace vw::client
