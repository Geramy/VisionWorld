#pragma once

#import <VWClient/Look/LookState.h>

#include <VWClientCore/Look/LookEditor.hpp>
#include <VWClientCore/Look/Wardrobe.hpp>

NS_ASSUME_NONNULL_BEGIN

@interface VWLookState (Bridge)
- (instancetype)initWithEditor:(const vw::client::LookEditor&)editor wardrobe:(const vw::client::Wardrobe&)wardrobe;
@end

NS_ASSUME_NONNULL_END
