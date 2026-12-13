#include <VWClient/Waypoints/WaypointSign.hpp>

#include <VWClient/App/AppText.hpp>
#include <VWClient/App/Visit.hpp>
#import <VWClient/App/WorldEngine.h>
#include <VWClient/Sign/SignPainter.hpp>
#include <VWClient/Waypoints/ShownWaypoint.hpp>

#include <utility>

using vw::client::WaypointKind;

static_assert(static_cast<int>(WaypointKind::Land) == VWWaypointKindLand &&
              static_cast<int>(WaypointKind::City) == VWWaypointKindCity &&
              static_cast<int>(WaypointKind::Group) == VWWaypointKindGroup &&
              static_cast<int>(WaypointKind::Friend) == VWWaypointKindFriend &&
              static_cast<int>(WaypointKind::Start) == VWWaypointKindStart &&
              static_cast<int>(WaypointKind::Marked) == VWWaypointKindMarked);

@implementation VWWaypointPlace

- (instancetype)initWithPlace:(const vw::client::WaypointWords::Place&)place {
    if (self = [super init]) {
        _kind = static_cast<VWWaypointKind>(place.kind);
        _name = vw::client::app_text(place.name);
        _city = vw::client::app_text(place.city);
        _metresAway = place.metres;
    }
    return self;
}

@end

@implementation VWWaypointSign {
    vw::client::WaypointWords _words;
}

- (instancetype)initWithWords:(const vw::client::WaypointWords&)words {
    if (self = [super init]) {
        _words = words;
        NSMutableArray<VWWaypointPlace*>* places = [NSMutableArray array];
        for (const auto& place : words.places) {
            [places addObject:[[VWWaypointPlace alloc] initWithPlace:place]];
        }
        _places = places;
    }
    return self;
}

- (const vw::client::WaypointWords&)words {
    return _words;
}

- (NSInteger)others {
    return static_cast<NSInteger>(_words.others);
}

- (NSString*)arrow {
    using Arrow = vw::client::WaypointWords::Arrow;
    switch (_words.arrow) {
        case Arrow::None:
            return nil;
        case Arrow::Left:
            return @"chevron.left";
        case Arrow::Right:
            return @"chevron.right";
        case Arrow::Up:
            return @"chevron.up";
        case Arrow::Down:
            return @"chevron.down";
    }
    return nil;
}

+ (CGFloat)lineHeight {
    return vw::client::ShownWaypoint::kLinePoints;
}

+ (CGFloat)pixelsPerPoint {
    return vw::client::ShownWaypoint::kPixelsPerPoint;
}

@end

@implementation VWWorldEngine (Waypoints)

- (void)onWaypoint:(void (^)(VWWaypointSign*))action {
    [self menu].waypoints->on_sign = [action](const vw::client::WaypointWords& words) {
        VWWaypointSign* const sign = [[VWWaypointSign alloc] initWithWords:words];
        dispatch_async(dispatch_get_main_queue(), ^{
            action(sign);
        });
    };
}

- (void)showWaypoint:(CGImageRef)picture sign:(VWWaypointSign*)sign {
    if (auto painted = vw::client::SignPainter::paint(picture, 0.0F)) {
        // What does not fit is asked for again.
        static_cast<void>([self menu].waypoints->pictures.post({sign.words, std::move(painted)}));
    }
}

@end
