#pragma once

#import <VWClient/Things/ObjectEditor.h>
#include <VWClientCore/Things/ObjectEditLink.hpp>

#include <memory>

NS_ASSUME_NONNULL_BEGIN

@interface VWObjectEditor ()
- (instancetype)initWithLink:(std::shared_ptr<vw::client::ObjectEditLink>)link;
@end

NS_ASSUME_NONNULL_END
