#pragma once

#import <Foundation/Foundation.h>

NS_ASSUME_NONNULL_BEGIN

typedef NS_ENUM(NSInteger, VWImportStage) {
    VWImportStageNothing,
    /// The file is still on its way, such as from iCloud.
    VWImportStageFetching,
    VWImportStageReading,
    VWImportStageShown,
    VWImportStageFailed,
    /// It is made ready for the world, as the player wants it there.
    VWImportStagePacking,
    /// It leaves the device.
    VWImportStageSending,
    /// It lies in the inventory.
    VWImportStageDone,
};

/// What a hand changes when it pinches the preview and drags.
typedef NS_ENUM(NSInteger, VWImportDrag) { VWImportDragMove, VWImportDragTurn, VWImportDragSize };

/// A unit that a file may be in.
@interface VWImportUnit : NSObject
@property(readonly) NSString* name;
@property(readonly) float metres;
@property(class, readonly) NSArray<VWImportUnit*>* all;
@end

/// Something to know before the import, and maybe a button that helps.
@interface VWImportAdvice : NSObject
@property(readonly) NSString* words;
@property(readonly, nullable) NSString* cure;
/// With that button, metres for each unit of the file.
@property(readonly) float metres;
@end

/// The file that the player looks at, as it is at one moment.
@interface VWImportView : NSObject
@property(readonly) VWImportStage stage;
/// Of the file, without its ending.
@property(readonly) NSString* name;
/// Why it cannot be shown.
@property(readonly, nullable) NSString* problem;
/// In metres, before it is turned.
@property(readonly) float width;
@property(readonly) float height;
@property(readonly) float depth;
/// For each unit of the file.
@property(readonly) float metres;
@property(readonly) NSInteger triangles;
@property(readonly) NSInteger pictures;
/// How much the world would keep of it, in bytes. 0 while that is being found out.
@property(readonly) NSInteger bytes;
/// Why it cannot be imported, or why that did not work.
@property(readonly, nullable) NSString* refusal;
/// How much of it has left, from 0 to 1.
@property(readonly) float share;
@property(readonly) NSArray<VWImportAdvice*>* advice;
@end

/// A file that the player may import. It stands in the world, seen by nobody else, and nothing
/// of it leaves the device before finish. Main thread only.
@interface VWImport : NSObject

- (void)open:(NSURL*)file;
/// Away with it, whatever it is doing.
- (void)takeAway;

@property(readonly) VWImportView* view;
/// Whether something was opened since the last call, so that its page should open.
- (BOOL)takeNews;

/// Brings it into the world: the player has it in their inventory, and it stands where they saw
/// it, if they may build there.
- (void)finish;
/// Not yet after all. It stays as it was before finish.
- (void)stopFinishing;

@property(nonatomic) VWImportDrag drag;
- (void)turnBy:(float)degrees NS_SWIFT_NAME(turn(by:));
/// Sets how many metres each unit of the file is.
- (void)setMetres:(float)metres NS_SWIFT_NAME(set(metres:));
/// For files with z up. A second time lays it down again.
- (void)standUp;
/// Puts it in front of the player.
- (void)bringHere;

/// Call it a few times a second.
- (void)tend;

@end

NS_ASSUME_NONNULL_END
