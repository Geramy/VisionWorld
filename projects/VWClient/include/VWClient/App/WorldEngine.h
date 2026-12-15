#pragma once

#import <CoreGraphics/CoreGraphics.h>
#import <Foundation/Foundation.h>

#import <VWClient/App/LemonMesh.h>
#import <VWClient/App/OptionPage.h>
#import <VWClient/App/WaypointSign.h>
#import <VWClient/Chat/Chat.h>
#import <VWClient/Friends/Friends.h>
#import <VWClient/Import/Import.h>
#import <VWClient/Inventory/Inventory.h>
#import <VWClient/Look/AvatarEditor.h>
#import <VWClient/Menu/ControllerWorldCommand.h>
#import <VWClient/Look/SkinChoice.h>
#import <VWClient/Rights/Rights.h>
#import <VWClient/Scripting/ScriptEditor.h>
#import <VWClient/Things/Building.h>
#import <VWClient/Things/ObjectEditor.h>
#import <VWClient/Voice/OwnEchoButton.h>
#import <VWClient/Voice/VoiceButtons.h>
#import <VWClient/Welcome/FirstStepsGuide.h>

NS_ASSUME_NONNULL_BEGIN

/// The whole world behind the first page of the app, on whatever device shows it.
@interface VWWorldEngine : NSObject

/// Measures how high the player's eyes are, as soon as they keep still for a second, and
/// brings them level with their avatar's. Each visit begins with that. Any thread may ask.
- (void)setMyHeight;

/// What others read above the head of somebody who typed this as their name.
+ (NSString*)nameOthersSeeFor:(NSString*)typed NS_SWIFT_NAME(nameOthersSee(for:));

/// Adds a line to the start-up log. Any thread may call it.
+ (void)log:(NSString*)line;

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

/// What the player has, on this visit. Any thread may ask.
@property(readonly) VWInventory* inventory;

/// The file that the player may import. It stays between visits.
@property(readonly) VWImport* importing;

/// What people write to each other. It stays between visits.
@property(readonly) VWChat* chat;
/// Who may do what on the land that the player chose last.
@property(readonly) VWRights* rights;

/// What the player builds during the visit. Main thread only.
@property(readonly) VWBuilding* building;
/// Changes how the player looks.
@property(readonly) VWAvatarEditor* avatarEditor;
@property(readonly) VWVoiceButtons* voice;
@property(readonly) VWOwnEcho* ownEcho;
@property(readonly) VWFirstStepsGuide* firstSteps;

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

/// Calls `action` with the page to open, on the main thread, when the player chose something
/// that needs one, such as for the name of a city. Set it before the world opens.
- (void)onPageNeeded:(void (^)(NSString*))action NS_SWIFT_NAME(onPageNeeded(_:));

/// Claims or renames that city. The answer comes as a notice. Main thread only.
- (void)nameCity:(NSString*)name NS_SWIFT_NAME(nameCity(_:));

/// While the menu is open the player does not walk.
@property BOOL isMenuOpen;

/// A controller action outside the menu. Main thread only.
- (void)controllerInWorld:(VWControllerWorldCommand)command NS_SWIFT_NAME(controllerInWorld(_:));

/// What is wrong with the connection, once it is worth telling the player. Ask a few
/// times a second, also outside the world, on the main thread only.
- (nullable NSString*)troubleInWorld:(BOOL)isInWorld NS_SWIFT_NAME(trouble(isInWorld:));

/// What the player should know about the last thing they asked for, once, such as why they
/// could not go somewhere. Main thread only.
- (nullable NSString*)takeNotice;
/// What to tell a player whose pictures are measured. It matters more than trouble.
- (nullable NSString*)meterWords;

/// Hangs a small sign in the world, or takes it away. Main thread only.
- (void)showSign:(nullable CGImageRef)picture metresWide:(float)metres;

@end

/// Asks the server to place or dismiss this player's companion. Main thread only.
FOUNDATION_EXPORT uint64_t VWLemonVisitNumber(VWWorldEngine* engine);
FOUNDATION_EXPORT BOOL VWRequestLemonWorld(VWWorldEngine* engine, uint64_t request, BOOL land, NSString* search);
FOUNDATION_EXPORT NSDictionary<NSString*, NSString*>* _Nullable VWReadLemonWorld(VWWorldEngine* engine, uint64_t request);
FOUNDATION_EXPORT void VWRequestLemonBot(VWWorldEngine* engine, BOOL spawn);

@interface VWWorldEngine (Waypoints)
/// The action gets each sign of a waypoint that must be painted, on the main thread.
- (void)onWaypoint:(void (^)(VWWaypointSign*))action NS_SWIFT_NAME(onWaypoint(_:));
/// Hangs what is painted on it in the world. Main thread only.
- (void)showWaypoint:(nullable CGImageRef)picture sign:(VWWaypointSign*)sign;
@end

@interface VWWorldEngine (Scripting)
/// The in-world Luau script editor and server-side AI helper for the selected object.
@property(readonly) VWScriptEditor* scriptEditor;
@end

@interface VWWorldEngine (ObjectEditing)
/// The in-world Object Edit Mode inspector (stats, physics settings, and object inventory).
@property(readonly) VWObjectEditor* objectEditor;
@end

NS_ASSUME_NONNULL_END
