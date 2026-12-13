#pragma once

#import <VWClient/Menu/GrownRow.h>

#include <VWClient/Menu/GrownRowLink.hpp>

#include <memory>

@interface VWGrownRow (Link)

- (instancetype)initWithLink:(std::shared_ptr<vw::client::GrownRowLink>)link;

@end
