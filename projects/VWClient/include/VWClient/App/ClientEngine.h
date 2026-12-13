#pragma once

#import <CompositorServices/CompositorServices.h>
#import <CoreGraphics/CoreGraphics.h>
#import <Foundation/Foundation.h>
#import <simd/simd.h>

#import <VWClient/App/OptionPage.h>
#import <VWClient/Chat/Chat.h>
#import <VWClient/Friends/Friends.h>
#import <VWClient/Look/AvatarEditor.h>

NS_ASSUME_NONNULL_BEGIN

typedef NS_ENUM(NSInteger, VWHand) { VWHandUnknown, VWHandLeft, VWHandRight };

/// The whole world behind the entrance window.
@interface VWClientEngine : NSObject

/// Draws the world until the system closes the immersive space. Blocks, so call
/// it on a thread of its own. NO when the space closed before anything was drawn.
- (BOOL)runInLayer:(cp_layer_renderer_t)layer NS_SWIFT_NAME(run(in:));

/// Measures how high the player's eyes are, as soon as they keep still for a second, and
/// brings them level with their avatar's. Each visit begins with that. Any thread may ask.
- (void)setMyHeight;

/// What others read above the head of somebody who typed this as their name.
+ (NSString*)nameOthersSeeFor:(NSString*)typed NS_SWIFT_NAME(nameOthersSee(for:));

/// Adds a line to the start-up log. Any thread may call it.
+ (void)log:(NSString*)line;

/// What a pinching hand does, in metres in the player's room. `eyes` and `gaze` say
/// where the player looks from and which way; `gaze` is zero when the system does not
/// tell. Main thread only.
- (void)pinch:(int64_t)pinch
         hand:(VWHand)hand
       isHeld:(BOOL)isHeld
           at:(simd_float3)position
  lookingFrom:(simd_float3)eyes
        along:(simd_float3)gaze
      seconds:(NSTimeInterval)seconds;

/// Reads from the settings which server to visit. NO when there is none, so that the player
/// is alone. Main thread only, before the first visit and never while the world is open.
- (BOOL)findServer;

/// How the latest visit is going, in a sentence for the player. Any thread may ask.
@property(readonly) NSString* connectionText;

/// Whether a server has let the player in, and how many others they can see.
@property(readonly) BOOL isConnected;
@property(readonly) NSInteger othersNearby;

/// Friends, as they are now. Any thread may ask.
@property(readonly) VWFriends* friends;

/// What people write to each other. It stays between visits.
@property(readonly) VWChat* chat;
/// Changes how the player looks.
@property(readonly) VWAvatarEditor* avatarEditor;

/// The names of all pages of the menu, as some have a button at the side of the view. Set it
/// before the world opens.
- (void)setMenuPages:(NSArray<NSString*>*)pages;

/// Calls `action`, on any thread, when the player pinches one of those buttons, with the
/// page that it opens or closes; "" is the first. Set it before the world opens.
- (void)onMenuAsked:(void (^)(NSString* page))action NS_SWIFT_NAME(onMenuAsked(_:));

/// Calls `action`, on the main thread, when a picture is needed of the options that are to
/// hang in the world. Set it before the world opens.
- (void)onOptions:(void (^)(VWOptionPage*))action NS_SWIFT_NAME(onOptions(_:));

/// Hangs them in the world, if the player still wants them. Main thread only.
- (void)showOptions:(nullable CGImageRef)picture page:(VWOptionPage*)page;

/// Puts the numbers on the buttons that open pages. Ask a few times a second.
- (void)countWhatWaits;

/// Calls `action` with the page to open, on any thread, when the player chose something that
/// needs the name of a city. Set it before the world opens.
- (void)onNameMissing:(void (^)(NSString*))action NS_SWIFT_NAME(onNameMissing(_:));

/// Claims or renames that city. The answer comes as a notice. Main thread only.
- (void)nameCity:(NSString*)name NS_SWIFT_NAME(nameCity(_:));

/// While the menu is open the player does not walk.
@property BOOL isMenuOpen;

/// What is wrong with the connection, once it is worth telling the player. Ask a few
/// times a second, also outside the world, on the main thread only.
- (nullable NSString*)troubleInWorld:(BOOL)isInWorld NS_SWIFT_NAME(trouble(isInWorld:));

/// What the player should know about the last thing they asked for, once, such as why they
/// could not go somewhere. Main thread only.
- (nullable NSString*)takeNotice;

/// Hangs a small sign in the world, or takes it away. Main thread only.
- (void)showSign:(nullable CGImageRef)picture metresWide:(float)metres;

@end

NS_ASSUME_NONNULL_END
