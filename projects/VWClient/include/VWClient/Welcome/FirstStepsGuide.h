#pragma once

#import <Foundation/Foundation.h>

NS_ASSUME_NONNULL_BEGIN

typedef NS_ENUM(NSInteger, VWFirstStep) {
    VWFirstStepNone,
    VWFirstStepWalk,
    VWFirstStepOpenMenu,
    VWFirstStepDone,
};

/// Has a newcomer walk a little and open the menu once. Main thread only.
@interface VWFirstStepsGuide : NSObject

/// As soon as they are in the world.
- (void)begin;

/// What to tell them now. Ask a few times a second.
- (VWFirstStep)stepInWorld:(BOOL)isInWorld menuOpen:(BOOL)isMenuOpen NS_SWIFT_NAME(step(isInWorld:isMenuOpen:));

@end

NS_ASSUME_NONNULL_END
