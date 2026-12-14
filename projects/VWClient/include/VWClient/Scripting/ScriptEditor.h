#pragma once

#import <Foundation/Foundation.h>

NS_ASSUME_NONNULL_BEGIN

typedef NS_ENUM(NSInteger, VWScriptAiStatus) {
    VWScriptAiStatusIdle = 0,
    VWScriptAiStatusWorking = 1,
    VWScriptAiStatusReady = 2,
    VWScriptAiStatusError = 3,
};

/// One compiler or world-rules diagnostic for the selected object's Luau script.
@interface VWScriptDiagnostic : NSObject
@property(readonly) BOOL isError;
@property(readonly) NSString* code;
@property(readonly) NSInteger line;
@property(readonly) NSInteger column;
@property(readonly) NSString* message;
@end

/// Snapshot and actions for the in-world Luau Script IDE and server-side AI helper.
@interface VWScriptEditor : NSObject

@property(readonly) uint64_t thingId;
@property(readonly) uint64_t revision;
@property(readonly) BOOL isKnown;
@property(readonly) BOOL canEdit;
@property(readonly) BOOL isRunning;
@property(readonly) BOOL canUndo;
@property(readonly) NSString* source;
@property(readonly) NSArray<VWScriptDiagnostic*>* diagnostics;
@property(readonly) NSArray<NSString*>* consoleLines;
@property(readonly) NSUInteger memoryBytes;
@property(readonly) VWScriptAiStatus aiStatus;
@property(readonly) NSString* aiReply;
@property(readonly) NSString* aiProposedSource;
@property(readonly) NSString* notice;

- (void)reload;
- (void)check:(NSString*)source NS_SWIFT_NAME(check(_:));
- (void)saveAndRun:(NSString*)source NS_SWIFT_NAME(saveAndRun(_:));
- (void)stop;
- (void)undo;
- (void)askAi:(NSString*)prompt
       source:(NSString*)source
      history:(NSArray<NSString*>*)history NS_SWIFT_NAME(askAi(_:source:history:));

@end

NS_ASSUME_NONNULL_END
