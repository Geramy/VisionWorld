#pragma once

#import <Foundation/Foundation.h>

NS_ASSUME_NONNULL_BEGIN

/// One of the shapes that a player can build with.
@interface VWBuildChoice : NSObject

/// In the order in which they are offered.
@property(class, readonly) NSArray<VWBuildChoice*>* all;

/// For the engine.
@property(readonly) NSInteger number;
/// In English. The app translates it.
@property(readonly) NSString* name;
/// The name of an SF Symbol.
@property(readonly) NSString* symbol;

@end

NS_ASSUME_NONNULL_END
