#pragma once

#import <Foundation/Foundation.h>
#import "LemonBeacons.h"

NS_ASSUME_NONNULL_BEGIN

/// All three calls may wait on the network. Use the LemonNetwork actor.
@interface VWLemonMesh : NSObject
+ (nullable NSString*)invitation;
+ (nullable NSDictionary<NSString*, NSString*>*)machines;
+ (NSInteger)portForNode:(NSString*)node NS_SWIFT_NAME(port(for:));
@end

NS_ASSUME_NONNULL_END
