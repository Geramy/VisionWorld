#pragma once

#import <VWClient/Things/Building.h>

#include <VWClient/Options/OptionsHelper.hpp>

#include <memory>

NS_ASSUME_NONNULL_BEGIN

@interface VWBuilding (Bridge)
- (instancetype)initWithOptions:(std::shared_ptr<vw::client::OptionsHelper>)options;
@end

NS_ASSUME_NONNULL_END
