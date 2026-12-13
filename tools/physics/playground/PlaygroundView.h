#pragma once

#import "PlaygroundScene.h"

/// Shows the playground and turns the mouse and keys into throwing, taking and building.
@interface PlaygroundView : SCNView <SCNSceneRendererDelegate>
- (instancetype)initWithFrame:(NSRect)frame scene:(PlaygroundScene*)shown;
@end
