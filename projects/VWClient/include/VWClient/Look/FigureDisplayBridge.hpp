#pragma once

#import <VWClient/Look/FigureDisplay.h>

#include <VWClientCore/Look/DressingRoom.hpp>

#include <memory>

NS_ASSUME_NONNULL_BEGIN

@interface VWFigureDisplay (Bridge)
- (instancetype)initWithLayer:(CAMetalLayer*)layer room:(std::shared_ptr<vw::client::DressingRoom>)room;
@end

NS_ASSUME_NONNULL_END
