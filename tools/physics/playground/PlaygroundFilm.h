#pragma once

#import "PlaygroundScene.h"

/// Plays a scene without a window and writes its pictures, 30 for each second, as
/// FOLDER/0000.png and so on. Two iron balls are thrown after two and four seconds.
@interface PlaygroundFilm : NSObject
+ (BOOL)write:(PlaygroundScene*)shown to:(NSString*)folder seconds:(double)seconds;
@end
