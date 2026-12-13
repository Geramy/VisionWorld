#pragma once

#import <Foundation/Foundation.h>

NS_ASSUME_NONNULL_BEGIN

/// The public test world, which has no encryption.
@interface VWOpenWorld : NSObject

/// What to tell people before they write something where others can read along. Nil in every
/// app that does not go to the public test world.
@property(class, readonly, nullable) NSString* warning;

@end

NS_ASSUME_NONNULL_END
