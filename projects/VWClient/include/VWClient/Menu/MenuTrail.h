#pragma once

#import <Foundation/Foundation.h>

NS_ASSUME_NONNULL_BEGIN

/// MenuState for Swift.
@interface VWMenuTrail : NSObject

- (instancetype)initWithPages:(NSArray<NSString*>*)pages NS_DESIGNATED_INITIALIZER;
- (instancetype)init NS_UNAVAILABLE;

- (void)enterWorld;
- (void)leaveWorld;
- (void)toggle;
- (void)close;
- (void)press:(NSString*)page;
- (void)open:(NSString*)page;
- (void)show:(NSArray<NSString*>*)trail;

@property(readonly) BOOL isOpen;
@property(readonly) NSArray<NSString*>* pages;

@end

NS_ASSUME_NONNULL_END
