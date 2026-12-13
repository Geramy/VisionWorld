#import <VWScreen/App/ScreenEngine.h>

#include <VWClient/App/Visit.hpp>
#include <VWClient/Debug/StartupLog.hpp>
#include <VWClientCore/Threads/LatestValue.hpp>
#include <VWClientCore/Touch/ThumbStick.hpp>
#include <VWScreen/Debug/ScreenCapture.hpp>
#include <VWScreen/Input/ScreenEvents.hpp>
#include <VWClient/View/DrawingThread.h>
#include <VWScreen/Visit/ScreenVisit.hpp>

#include <memory>
#include <optional>

static_assert(static_cast<int>(vw::client::WalkKey::Run) == VWWalkKeyRun &&
              static_cast<int>(vw::client::WalkKey::Left) == VWWalkKeyLeft);

namespace {

vw::client::ScreenSpot spot_of(CGPoint point) {
    return {static_cast<float>(point.x), static_cast<float>(point.y)};
}

/// In front of a screen nobody gets sick from running, so it needs no setting to begin with.
void choose_first_settings() {
    NSString* const kChosen = @"ScreenSettingsChosen";
    NSUserDefaults* settings = NSUserDefaults.standardUserDefaults;
    if (![settings boolForKey:kChosen]) {
        [settings setBool:YES forKey:kChosen];
        [settings setBool:YES forKey:@"Running"];
        [settings setObject:@"off" forKey:@"DarkEdges"];
    }
}

}  // namespace

@implementation VWScreenEngine {
    vw::client::ScreenEvents _events;
    vw::client::ScreenShape _screen;
    std::optional<vw::client::StickPlaced> _stick_place;
    /// As the drawing thread last had it.
    std::shared_ptr<vw::client::LatestValue<vw::client::ThumbStick>> _stick_news;
    vw::client::ThumbStick _stick;
    VWDrawingThread* _drawing;
}

- (instancetype)init {
    choose_first_settings();
    return [super init];
}

- (void)enterWithLayer:(CAMetalLayer*)layer {
    [self leave];
    id<MTLDevice> device = MTLCreateSystemDefaultDevice();
    layer.device = device;
    layer.pixelFormat = vw::client::ScreenPicture::kFormats.color;
    layer.framebufferOnly = !vw::client::ScreenCapture::is_wanted();
    const auto visit = [self beginVisit];
    const auto* menu = &self.menu;
    const auto stick = std::make_shared<vw::client::LatestValue<vw::client::ThumbStick>>();
    _stick_news = stick;
    _stick = {};
    auto* events = &_events;
    static_cast<void>(events->take());
    events->add(_screen);
    if (_stick_place) {
        events->add(*_stick_place);
    }
    _drawing = [[VWDrawingThread alloc] initWithLayer:layer painter:^{
        // Built there, as the land and the people are for that thread.
        auto world = std::make_shared<vw::client::ScreenVisit>(
            device, [device newDefaultLibrary], *visit, *menu, *events);
        auto capture = std::make_shared<vw::client::ScreenCapture>(device);
        // The visit lives as long as what is drawn of it.
        return ^(id<CAMetalDrawable> drawable, CFTimeInterval shown_at) {
            static_cast<void>(visit);
            world->draw(drawable.texture, shown_at, [&](id<MTLCommandBuffer> commands) {
                capture->encode(commands, drawable.texture);
                [commands presentDrawable:drawable];
            });
            stick->publish(world->body().stick());
        };
    }];
    vw::client::StartupLog::write("The world is open on a screen");
}

- (void)leave {
    [_drawing finish];
    _drawing = nil;
}

- (void)dealloc {
    [_drawing finish];
}

- (void)setIsPaused:(BOOL)isPaused {
    _drawing.isPaused = isPaused;
}

- (BOOL)isPaused {
    return _drawing.isPaused;
}

- (void)showSize:(CGSize)size
       safeLeft:(CGFloat)left
          right:(CGFloat)right
            top:(CGFloat)top
         bottom:(CGFloat)bottom {
    if (size.width < 1 || size.height < 1) {
        return;
    }
    _screen = {.width = static_cast<float>(size.width),
               .height = static_cast<float>(size.height),
               .safe_left = static_cast<float>(left),
               .safe_right = static_cast<float>(right),
               .safe_top = static_cast<float>(top),
               .safe_bottom = static_cast<float>(bottom)};
    _events.add(_screen);
}

- (void)placeStickAt:(CGPoint)middle {
    _stick_place = {spot_of(middle)};
    _events.add(*_stick_place);
}

- (void)finger:(int64_t)finger downAt:(CGPoint)spot asksForOptions:(BOOL)asksForOptions {
    _events.add(vw::client::FingerDown{finger, spot_of(spot), static_cast<bool>(asksForOptions)});
}

- (void)finger:(int64_t)finger movedTo:(CGPoint)spot {
    _events.add(vw::client::FingerMoved{finger, spot_of(spot)});
}

- (void)fingerUp:(int64_t)finger {
    _events.add(vw::client::FingerUp{finger});
}

- (void)turnRight:(CGFloat)right down:(CGFloat)down {
    _events.add(vw::client::ViewTurned{static_cast<float>(right), static_cast<float>(down)});
}

- (void)key:(VWWalkKey)key isDown:(BOOL)isDown {
    _events.add(vw::client::KeyChanged{static_cast<vw::client::WalkKey>(key), static_cast<bool>(isDown)});
}

- (void)releaseKeys {
    _events.add(vw::client::KeysReleased{});
}

- (VWStickPlace)stick {
    if (const auto* news = _stick_news ? _stick_news->take() : nullptr) {
        _stick = *news;
    }
    const auto knob = _stick.knob();
    return {.isHeld = _stick.middle().has_value(),
            .knob = {knob.x, knob.y},
            .radius = vw::client::ThumbStick::kRadiusPoints};
}

- (void)jump {
    _events.add(vw::client::JumpPressed{});
}

@end
