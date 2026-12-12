#import <VWClient/App/ClientEngine.h>

#include <VWClient/App/ServerSetting.hpp>
#include <VWClient/Debug/StartupLog.hpp>
#include <VWClient/Input/HandReader.hpp>
#include <VWClient/Net/WorldConnection.hpp>
#include <VWClient/Render/FrameLoop.hpp>

#include <memory>

#if !__has_feature(objc_arc)
#error "Without automatic reference counting the app leaks memory in every frame."
#endif

using Report = std::atomic<vw::client::ConnectionReport>;

@implementation VWClientEngine {
    /// Stays between visits, as finding the server may take long.
    vw::client::ServerSetting::Door _door;
    /// Each visit gets its own, so one that is still ending does not mix with the next.
    std::shared_ptr<Report> _report;
    std::shared_ptr<vw::client::HandReader> _hands;
}

- (instancetype)init {
    if (self = [super init]) {
        _door = vw::client::ServerSetting::door();
        _report = std::make_shared<Report>();
        _hands = std::make_shared<vw::client::HandReader>();
    }
    return self;
}

- (BOOL)runInLayer:(cp_layer_renderer_t)layer {
    const auto report = std::make_shared<Report>();
    const auto hands = std::make_shared<vw::client::HandReader>();
    @synchronized(self) {
        _report = report;
        _hands = hands;
    }
    vw::client::WorldConnection connection{_door, report};
    return vw::client::FrameLoop{layer, *hands, connection}.run();
}

+ (void)log:(NSString*)line {
    vw::client::StartupLog::write(line.UTF8String);
}

- (void)pinch:(int64_t)pinch
         hand:(VWHand)hand
       isHeld:(BOOL)isHeld
           at:(simd_float3)position
      seconds:(NSTimeInterval)seconds {
    static_assert(static_cast<int>(vw::client::Hand::Left) == VWHandLeft &&
                  static_cast<int>(vw::client::Hand::Right) == VWHandRight);
    @synchronized(self) {
        _hands->pinch({.id = pinch,
                       .hand = static_cast<vw::client::Hand>(hand),
                       .is_held = static_cast<bool>(isHeld),
                       .seconds = seconds,
                       .x = position.x,
                       .z = position.z});
    }
}

- (NSString*)connectionText {
    @synchronized(self) {
        return @(_report->load().in_words().c_str());
    }
}

@end
