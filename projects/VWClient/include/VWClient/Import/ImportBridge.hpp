#pragma once

#import <VWClient/Import/Import.h>

#include <VWClientCore/Files/FileLink.hpp>
#include <VWClientCore/Import/PreviewLink.hpp>
#include <VWClientCore/Import/PreviewModel.hpp>

#include <cstddef>
#include <memory>
#include <string>

namespace vw::client {

struct Visit;

/// What the page shows of an import that has not failed.
struct ImportNews {
    const PreviewFacts& facts;
    PreviewLink::Report report{};
    /// After packing. 0 while nobody knows.
    std::size_t bytes = 0;
    /// Why it cannot be imported, or why that did not work.
    std::string refusal{};
    float share = 0.0F;
};

}  // namespace vw::client

NS_ASSUME_NONNULL_BEGIN

@interface VWImportView (Bridge)
- (instancetype)initWithStage:(VWImportStage)stage
                         name:(const std::string&)name
                      problem:(const std::string&)problem;
- (instancetype)initWithStage:(VWImportStage)stage news:(const vw::client::ImportNews&)news;
@end

@interface VWImport (Bridge)
/// For all visits, as a file may need more than one.
- (std::shared_ptr<vw::client::FileLink>)files;
/// The visit that begins now. Any thread may tell.
- (void)showIn:(std::shared_ptr<vw::client::Visit>)visit;
@end

NS_ASSUME_NONNULL_END
