#pragma once

#import <VWClient/Import/Import.h>

#include <VWClientCore/Import/PreviewLink.hpp>
#include <VWClientCore/Import/PreviewModel.hpp>

#include <memory>
#include <string>

NS_ASSUME_NONNULL_BEGIN

@interface VWImportView (Bridge)
- (instancetype)initWithStage:(VWImportStage)stage
                         name:(const std::string&)name
                      problem:(const std::string&)problem;
- (instancetype)initWithFacts:(const vw::client::PreviewFacts&)facts
                       report:(const vw::client::PreviewLink::Report&)report;
@end

@interface VWImport (Bridge)
/// The visit that begins now. Any thread may tell.
- (void)showIn:(std::shared_ptr<vw::client::PreviewLink>)link;
@end

NS_ASSUME_NONNULL_END
