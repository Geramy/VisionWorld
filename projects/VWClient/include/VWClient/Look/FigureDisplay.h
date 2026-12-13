#pragma once

#import <Foundation/Foundation.h>
#import <QuartzCore/QuartzCore.h>

NS_ASSUME_NONNULL_BEGIN

/// Draws the figure of VWAvatarEditor into a layer, for someone who is not in the world. It
/// also reads the people from the app, which the editor waits for. Main thread only.
@interface VWFigureDisplay : NSObject

/// Whether the picture comes up to the face.
@property BOOL showsFace;

/// Lets go of the people and of the layer. Call it before the world opens.
- (void)finish;

@end

NS_ASSUME_NONNULL_END
