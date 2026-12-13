#pragma once

#import <VWClient/Things/BuildChoice.h>

NS_ASSUME_NONNULL_BEGIN

/// What the page of the hammer does during a visit. Main thread only.
@interface VWBuilding : NSObject

- (instancetype)init NS_UNAVAILABLE;

/// Puts that on the ground before the player.
- (void)place:(VWBuildChoice*)shape NS_SWIFT_NAME(place(_:));

/// Undoes what the player placed, moved, changed or took away last.
- (void)takeBackLastChange;

@end

NS_ASSUME_NONNULL_END
