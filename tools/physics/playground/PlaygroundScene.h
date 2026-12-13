#pragma once

#import <SceneKit/SceneKit.h>

#include "Playground.hpp"

/// The playground as SceneKit draws it, in a window or into a file.
@interface PlaygroundScene : NSObject
@property(readonly) SCNScene* scene;
@property(readonly) SCNNode* camera;
/// Things are in here, in the axes of the planet and from the middle of the playground.
@property(readonly) SCNNode* planet;
@property(readonly) vw::playground::Playground& playground;
- (void)start:(NSString*)name;
/// Turns the camera, in radians.
- (void)lookTo:(double)turn tilt:(double)tilt;
/// Puts everything where it is now.
- (void)show;
@end
