#pragma once

#import <Foundation/Foundation.h>

NS_ASSUME_NONNULL_BEGIN

typedef NS_ENUM(NSInteger, VWWindowStep) { VWWindowStepNone, VWWindowStepOpen, VWWindowStepClose };

/// WindowKeeper for Swift.
@interface VWWindowKeeping : NSObject

- (VWWindowStep)nextInWorld:(BOOL)isInWorld
                 isMenuOpen:(BOOL)isMenuOpen
                  hasWindow:(BOOL)hasWindow
                        now:(NSTimeInterval)now;

@end

NS_ASSUME_NONNULL_END
