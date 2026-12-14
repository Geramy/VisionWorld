#pragma once

#import <Foundation/Foundation.h>

NS_ASSUME_NONNULL_BEGIN

@interface VWLemonBeacons : NSObject
- (nullable instancetype)initWithPort:(uint16_t)port;
- (void)receive:(void (^)(NSString* host, NSData* packet))take;
@end

NS_ASSUME_NONNULL_END
