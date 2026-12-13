#pragma once

#import <VWClient/Welcome/FirstStepsGuide.h>

#include <atomic>
#include <memory>

@interface VWFirstStepsGuide ()
- (instancetype)initWithMetres:(std::shared_ptr<const std::atomic<float>>)metres;
@end
