#pragma once

#import <VWClient/App/WaypointSign.h>

#include <VWClient/Waypoints/WaypointLink.hpp>

/// For the engine.
@interface VWWaypointSign (Words)

- (nonnull instancetype)initWithWords:(const vw::client::WaypointWords&)words;
@property(readonly) const vw::client::WaypointWords& words;

@end
