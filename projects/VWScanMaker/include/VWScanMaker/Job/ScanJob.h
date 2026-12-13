#pragma once

#import <Foundation/Foundation.h>
#import <simd/simd.h>

NS_ASSUME_NONNULL_BEGIN

/// What Swift needs of making a model: only Swift can talk to Object Capture.
@interface VWScanJob : NSObject

/// Copies the photos of one thing into `pictures`, with one picture in each file.
- (instancetype)initWithPhotos:(NSURL*)photos pictures:(NSURL*)pictures NS_DESIGNATED_INITIALIZER;
- (instancetype)init NS_UNAVAILABLE;

@property(nonatomic, readonly) NSInteger pictureCount;
@property(nonatomic, readonly) NSInteger stereoCount;
@property(nonatomic, readonly) NSArray<NSString*>* unreadable;

/// Where the camera of a picture was found to be.
- (void)setPosition:(simd_float3)position turn:(simd_quatf)turn ofPicture:(NSString*)name;

/// Writes all levels, the finest first, into one .glb file. `height` in metres replaces the
/// measured size; 0 means that nobody has measured it by hand.
- (BOOL)writeModels:(NSArray<NSURL*>*)models
             toFile:(NSURL*)file
             height:(float)height
              error:(NSError**)error NS_SWIFT_NAME(write(_:to:height:));

/// How the size was found, in words, and the size of the thing.
@property(nonatomic, readonly, copy) NSString* report;

@end

NS_ASSUME_NONNULL_END
