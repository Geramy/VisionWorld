#pragma once

#import <VWClient/Look/AvatarEditor.h>

NS_ASSUME_NONNULL_BEGIN

/// Skins that the player painted with a program of their own.
@interface VWSkinChoice : NSObject

- (instancetype)initWithEditor:(VWAvatarEditor*)editor NS_DESIGNATED_INITIALIZER;
- (instancetype)init NS_UNAVAILABLE;

/// Puts a picture on. `isOfMakeHuman` says that it follows the layout of MakeHuman and not the
/// template of templateWithCompletion. Says what is wrong with it, in English, or null.
- (void)chooseSkin:(NSURL*)file
     isOfMakeHuman:(BOOL)isOfMakeHuman
        completion:(void (^)(NSString* _Nullable problem))completion
    NS_SWIFT_NAME(choose(skin:isOfMakeHuman:completion:));
- (void)takeSkinOff;

/// The skin of the figure as a .png to paint on, without one that was painted before. Null for
/// somebody whose skin nobody can paint.
- (void)templateWithCompletion:(void (^)(NSData* _Nullable picture))completion NS_SWIFT_NAME(template(completion:));
/// Lines and names to lay over it, as a .png.
@property(readonly, nullable) NSData* skinGuide;

@end

NS_ASSUME_NONNULL_END
