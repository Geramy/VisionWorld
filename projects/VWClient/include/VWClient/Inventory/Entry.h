#pragma once

#import <Foundation/Foundation.h>

NS_ASSUME_NONNULL_BEGIN

/// A folder or an item, as the server names it. 0 is the top folder.
typedef uint64_t VWEntryNumber;

typedef NS_ENUM(NSInteger, VWEntryKind) {
    VWEntryKindFolder,
    VWEntryKindThing,
    VWEntryKindLook,
    VWEntryKindClothes,
    VWEntryKindPicture,
    VWEntryKindNote,
    VWEntryKindPlace,
    VWEntryKindScript,
    VWEntryKindScan,
};

/// What the player can do with an entry. Show them in the order in which they come.
typedef NS_ENUM(NSInteger, VWEntryOption) {
    VWEntryOptionOpen,
    VWEntryOptionGoThere,
    VWEntryOptionPlaceIt,
    VWEntryOptionRename,
    VWEntryOptionMove,
    VWEntryOptionCopy,
    VWEntryOptionRights,
    VWEntryOptionGiveAway,
    VWEntryOptionThrowAway,
    VWEntryOptionRestore,
    VWEntryOptionRemove,
    VWEntryOptionEmptyTrash,
};

/// In English, for translation.
FOUNDATION_EXPORT NSString* VWNameOfEntryOption(VWEntryOption option)
    NS_SWIFT_NAME(getter:VWEntryOption.name(self:));

typedef NS_OPTIONS(NSUInteger, VWEntryRights) {
    VWEntryRightsCopy = 1,
    VWEntryRightsChange = 2,
    VWEntryRightsGiveAway = 4,
};

/// A folder or an item, as it was at one moment.
@interface VWEntry : NSObject
@property(readonly) VWEntryNumber number;
@property(readonly) VWEntryKind kind;
@property(readonly) NSString* name;
/// Nothing for the folders that everyone has.
@property(readonly, nullable) NSDate* changedAt;
/// Who made it, when that was someone else.
@property(readonly, nullable) NSString* maker;
/// The name of its folder, only for what a search found.
@property(readonly, nullable) NSString* liesIn;
/// What the player may do with it, and what the next owner may.
@property(readonly) VWEntryRights allowed;
@property(readonly) VWEntryRights nextOwner;
/// VWEntryOption, see there.
@property(readonly) NSArray<NSNumber*>* options;
/// Everyone has this folder.
@property(readonly) BOOL isHome;
@end

NS_ASSUME_NONNULL_END
