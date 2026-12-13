#import "PlaygroundView.h"

#include <algorithm>
#include <mutex>

using vw::physics::BodyId;
using vw::physics::Real3;

namespace {

Real3 real(const SCNVector3& v) {
    return {static_cast<float>(v.x), static_cast<float>(v.y), static_cast<float>(v.z)};
}

}  // namespace

@implementation PlaygroundView {
    PlaygroundScene* _shown;
    std::mutex _mutex;
    NSTextField* _words;
    double _turn;
    double _tilt;
    double _last;
    float _distance;
    bool _isPaused;
}

- (instancetype)initWithFrame:(NSRect)frame scene:(PlaygroundScene*)shown {
    self = [super initWithFrame:frame options:nil];
    _shown = shown;
    _tilt = -0.15;
    [_shown lookTo:_turn tilt:_tilt];
    self.scene = shown.scene;
    self.pointOfView = shown.camera;
    self.delegate = self;
    self.rendersContinuously = YES;
    self.antialiasingMode = SCNAntialiasingModeMultisampling4X;

    _words = [NSTextField wrappingLabelWithString:@""];
    _words.font = [NSFont monospacedSystemFontOfSize:12 weight:NSFontWeightRegular];
    _words.textColor = NSColor.blackColor;
    _words.frame = NSMakeRect(12, frame.size.height - 112, 700, 100);
    _words.autoresizingMask = NSViewMinYMargin;
    [self addSubview:_words];
    return self;
}

- (BOOL)acceptsFirstResponder { return YES; }

- (void)renderer:(id<SCNSceneRenderer>)renderer updateAtTime:(NSTimeInterval)time {
    const std::lock_guard lock{_mutex};
    constexpr double kStep = 1.0 / vw::physics::Settings::kStepsPerSecond;
    constexpr double kLongest = 4 * kStep;
    _last = time - _last > kLongest ? time - kLongest : _last;
    for (; _last + kStep <= time; _last += kStep) {
        if (!_isPaused) {
            _shown.playground.step();
        }
    }
    [_shown show];
    auto* words = [NSString
        stringWithFormat:@"%zu things, %zu awake, %.3f ms per step\n"
                         @"click: throw a ball    shift click: an iron ball    drag a thing: take "
                         @"it, let go to throw\nright drag: look around    W A S D Q E: move\n1 "
                         @"tower  2 pyramid  3 wall  4 heap of 300    P pause    R clear",
                         _shown.playground.count(), _shown.playground.awake(),
                         _shown.playground.step_milliseconds()];
    dispatch_async(dispatch_get_main_queue(), ^{ self->_words.stringValue = words; });
}

/// A way on the screen, in the axes of the planet.
- (Real3)wayThrough:(NSPoint)point from:(Real3*)from {
    const auto near = [self unprojectPoint:SCNVector3Make(point.x, point.y, 0)];
    const auto far = [self unprojectPoint:SCNVector3Make(point.x, point.y, 1)];
    const auto start = real([_shown.planet convertPosition:near fromNode:nil]);
    const auto end = real([_shown.planet convertPosition:far fromNode:nil]);
    *from = start;
    return (end - start).normalized();
}

- (void)mouseDown:(NSEvent*)event {
    const auto point = [self convertPoint:event.locationInWindow fromView:nil];
    Real3 from;
    const auto way = [self wayThrough:point from:&from];
    const bool is_heavy = (event.modifierFlags & NSEventModifierFlagShift) != 0;
    SCNHitTestResult* hit = is_heavy ? nil : [self hitTest:point options:nil].firstObject;
    const std::lock_guard lock{_mutex};
    if (hit.node.name != nil) {
        const auto place = real([_shown.planet convertPosition:hit.node.position fromNode:_shown.planet]);
        _distance = (place - from).length();
        _shown.playground.take(BodyId{static_cast<std::uint32_t>(hit.node.name.integerValue)});
    } else {
        constexpr float kMetresPerSecond = 18.0F;
        _shown.playground.throw_ball(from + way * 0.5F, way * kMetresPerSecond, is_heavy);
    }
}

- (void)mouseDragged:(NSEvent*)event {
    Real3 from;
    const auto way = [self wayThrough:[self convertPoint:event.locationInWindow fromView:nil]
                                 from:&from];
    const std::lock_guard lock{_mutex};
    _shown.playground.hold_at(from + way * _distance);
}

- (void)mouseUp:(NSEvent*)event {
    const std::lock_guard lock{_mutex};
    _shown.playground.let_go();
}

- (void)rightMouseDragged:(NSEvent*)event {
    _turn -= event.deltaX * 0.004;
    _tilt = std::clamp(_tilt - event.deltaY * 0.004, -1.5, 1.5);
    [_shown lookTo:_turn tilt:_tilt];
}

- (void)keyDown:(NSEvent*)event {
    const auto key = [event.charactersIgnoringModifiers.lowercaseString characterAtIndex:0];
    const auto forward = _shown.camera.simdWorldFront * 0.4F;
    const auto right = _shown.camera.simdWorldRight * 0.4F;
    const simd_float3 up{0.0F, 0.4F, 0.0F};
    switch (key) {
        case 'w': _shown.camera.simdPosition += forward; return;
        case 's': _shown.camera.simdPosition -= forward; return;
        case 'd': _shown.camera.simdPosition += right; return;
        case 'a': _shown.camera.simdPosition -= right; return;
        case 'e': _shown.camera.simdPosition += up; return;
        case 'q': _shown.camera.simdPosition -= up; return;
        default: break;
    }
    const std::lock_guard lock{_mutex};
    switch (key) {
        case '1': _shown.playground.build_tower(15); break;
        case '2': _shown.playground.build_pyramid(10); break;
        case '3': _shown.playground.build_wall(); break;
        case '4': _shown.playground.drop_heap(300); break;
        case 'p': _isPaused = !_isPaused; break;
        case 'r': _shown.playground.clear(); break;
        default: [super keyDown:event]; break;
    }
}

@end
