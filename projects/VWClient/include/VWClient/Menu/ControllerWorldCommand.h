#pragma once

#import <Foundation/Foundation.h>

/// What the game controller asks for while it is in the world.
typedef NS_ENUM(NSInteger, VWControllerWorldCommand) {
    VWControllerWorldCommandUp,
    VWControllerWorldCommandDown,
    VWControllerWorldCommandLeft,
    VWControllerWorldCommandRight,
    VWControllerWorldCommandAccept,
    VWControllerWorldCommandBack,
    VWControllerWorldCommandToolbar,
    VWControllerWorldCommandTarget,
};
