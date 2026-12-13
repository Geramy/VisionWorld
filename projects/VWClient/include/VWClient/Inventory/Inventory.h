#pragma once

#import <VWClient/Inventory/Entry.h>

NS_ASSUME_NONNULL_BEGIN

typedef NS_ENUM(NSInteger, VWEntrySort) { VWEntrySortName, VWEntrySortNewest, VWEntrySortKind };

/// A folder on the way to the open one.
@interface VWFolderStep : NSObject
@property(readonly) VWEntryNumber number;
@property(readonly) NSString* name;
@end

/// Something that another person gave, and that waits for a yes or no.
@interface VWGift : NSObject
@property(readonly) uint64_t number;
@property(readonly) NSString* giver;
/// The first thing in it, and how many there are.
@property(readonly) VWEntryKind kind;
@property(readonly) NSString* name;
@property(readonly) NSInteger count;
@end

/// What the player looks at, as it was at one moment.
@interface VWInventoryView : NSObject
@property(readonly) BOOL isConnected;
/// Whether the server does not know who the player is, so nothing can be kept for them.
@property(readonly) BOOL isGuest;
/// Whether all entries have arrived.
@property(readonly) BOOL isComplete;
@property(readonly) BOOL isSearch;
/// Whether the open folder is the trash or lies in it.
@property(readonly) BOOL isInTrash;
/// To the open folder, which comes last. Without the top.
@property(readonly) NSArray<VWFolderStep*>* path;
/// Sorted, folders first.
@property(readonly) NSArray<VWEntry*>* entries;
/// Whatever the player looks at.
@property(readonly) NSArray<VWGift*>* gifts;
/// What can be done with all of these at once, as VWEntryOption.
- (NSArray<NSNumber*>*)optionsForEntries:(NSSet<NSNumber*>*)numbers NS_SWIFT_NAME(options(for:));
@end

/// What became of something that the player wanted.
@interface VWInventoryOutcome : NSObject
/// Nothing when it was done, or why not.
@property(readonly, nullable) NSString* problem;
/// The new entry, or 0.
@property(readonly) VWEntryNumber made;
/// What is in the note that was read.
@property(readonly) NSString* text;
@end

/// A wish that is under way.
typedef uint64_t VWInventoryWish;

/// The player's inventory. The server keeps it and decides; this only asks. Any thread may
/// use it, for as long as the visit lasts.
@interface VWInventory : NSObject

/// Nothing while it is still the same as `known`.
- (nullable VWInventoryView*)viewAfter:(nullable VWInventoryView*)known
                                  sort:(VWEntrySort)sort NS_SWIFT_NAME(view(after:sort:));

/// What to show from now on.
- (void)openFolder:(VWEntryNumber)folder NS_SWIFT_NAME(open(_:));
- (void)searchFor:(NSString*)text NS_SWIFT_NAME(search(for:));
- (void)lookAway;

- (VWInventoryWish)makeFolder:(NSString*)name
                           in:(VWEntryNumber)folder NS_SWIFT_NAME(makeFolder(_:in:));
- (VWInventoryWish)keepNote:(NSString*)text
                      named:(NSString*)name
                         in:(VWEntryNumber)folder NS_SWIFT_NAME(keepNote(_:named:in:));
/// The spot where the player stands.
- (VWInventoryWish)keepPlaceNamed:(NSString*)name
                               in:(VWEntryNumber)folder NS_SWIFT_NAME(keepPlace(named:in:));
- (VWInventoryWish)writeNote:(NSString*)text
                          to:(VWEntryNumber)note NS_SWIFT_NAME(write(_:to:));
- (VWInventoryWish)read:(VWEntryNumber)item;
- (VWInventoryWish)rename:(VWEntryNumber)entry to:(NSString*)name;
- (VWInventoryWish)move:(NSArray<NSNumber*>*)entries to:(VWEntryNumber)folder;
- (VWInventoryWish)copy:(NSArray<NSNumber*>*)entries
                     to:(VWEntryNumber)folder NS_SWIFT_NAME(makeCopy(of:in:));
- (VWInventoryWish)letNextOwner:(VWEntryRights)rights
                        entries:(NSArray<NSNumber*>*)entries
    NS_SWIFT_NAME(letNextOwner(_:of:));
- (VWInventoryWish)throwAway:(NSArray<NSNumber*>*)entries;
- (VWInventoryWish)restore:(NSArray<NSNumber*>*)entries;
/// For good, and only from the trash.
- (VWInventoryWish)remove:(NSArray<NSNumber*>*)entries;
- (VWInventoryWish)emptyTrash;

/// To a friend, who is asked first.
- (VWInventoryWish)give:(NSArray<NSNumber*>*)entries
               toPerson:(uint64_t)person NS_SWIFT_NAME(give(_:to:));
- (VWInventoryWish)answerGift:(uint64_t)gift
                      takesIt:(BOOL)takesIt NS_SWIFT_NAME(answer(gift:takesIt:));

/// Nothing while it is under way. Each outcome is there once.
- (nullable VWInventoryOutcome*)takeOutcome:(VWInventoryWish)wish;

/// Travels to a place that was read. NO when it is none.
- (BOOL)goToPlaceIn:(VWInventoryOutcome*)outcome NS_SWIFT_NAME(go(to:));
/// Puts a thing that was read into the world, in front of the player. NO when it is none. Main
/// thread only.
- (BOOL)placeThingIn:(VWInventoryOutcome*)outcome NS_SWIFT_NAME(place(_:));

@end

NS_ASSUME_NONNULL_END
