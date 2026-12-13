#include <VWClient/Import/PreviewFile.hpp>

#include <VWClient/App/AppText.hpp>
#include <VWClient/Models/ModelUpload.hpp>
#include <VWClientCore/Import/PreviewAdvice.hpp>
#include <VWScanCore/Model/ModelBox.hpp>
#include <VWScanCore/Model/ModelFormats.hpp>
#include <VWShared/Things/ImportLimits.hpp>

#include <cstdint>
#include <format>
#include <memory>
#include <span>
#include <utility>

namespace vw::client {
namespace {

/// Wider than what a server takes: whoever looks at a file of their own should see what is
/// wrong with it. Files in millimetres are a thousand times too large at first.
constexpr scan::ModelLimits kLimits{.file_bytes = things::ImportLimits::kOpenedBytes,
                                    .text_bytes = 16U << 20U,
                                    .triangles = things::ImportLimits::kOpenedTriangles,
                                    .levels = 10,
                                    .picture_side = things::ImportLimits::kOpenedPictureSide,
                                    .longest_side_metres = 1e6F};

constexpr const char* kCannotOpen = "The file could not be opened.";

/// Empty when it could not be opened.
NSData* contents_of(NSURL* file, std::uint64_t& too_large) {
    NSNumber* size = nil;
    if ([file getResourceValue:&size forKey:NSURLFileSizeKey error:nil] &&
        size.unsignedLongLongValue > kLimits.file_bytes) {
        too_large = size.unsignedLongLongValue;
        return nil;
    }
    return [NSData dataWithContentsOfURL:file options:0 error:nil];
}

PreviewFacts facts_of(NSURL* file, const scan::Model& model) {
    const auto& finest = model.levels.front();
    const auto box = scan::ModelBox::of(finest.points);
    return {.name = text_from(file.lastPathComponent.stringByDeletingPathExtension),
            .low = box.low,
            .high = box.high,
            .triangles = finest.triangles(),
            .pictures = model.pictures.size(),
            .missing_pictures = model.missing_pictures,
            .has_skeleton = model.has_skeleton};
}

}  // namespace

PreviewFile::Reading PreviewFile::read(NSURL* file, id<MTLDevice> device,
                                       const std::function<void()>& on_arrived) {
    // Files that came with the app or lie in its own folders need no such permission.
    const bool is_allowed = [file startAccessingSecurityScopedResource];
    __block NSData* data = nil;
    __block std::uint64_t too_large = 0;
    // Waits until the file has come from iCloud, and keeps others from changing it meanwhile.
    [[NSFileCoordinator new] coordinateReadingItemAtURL:file
                                                options:NSFileCoordinatorReadingWithoutChanges
                                                  error:nil
                                             byAccessor:^(NSURL* here) {
                                                 std::uint64_t bytes = 0;
                                                 data = contents_of(here, bytes);
                                                 too_large = bytes;
                                             }];
    if (is_allowed) {
        [file stopAccessingSecurityScopedResource];
    }
    on_arrived();
    if (data == nil) {
        return {.problem = too_large == 0 ? kCannotOpen
                                        : std::format("The file has {} MB, and {} MB is the most that can be opened. Use "
                                                      "smaller pictures or fewer triangles in the tool that made it.",
                                                      too_large >> 20U, kLimits.file_bytes >> 20U)};
    }
    const ByteView bytes{static_cast<const std::byte*>(data.bytes), data.length};
    auto reading =
        scan::ModelFormats::read(bytes, text_from(file.pathExtension.lowercaseString), kLimits);
    if (reading.trouble != scan::ModelTrouble::kNone) {
        return {.problem = std::string{words_for(reading.trouble)}};
    }
    auto facts = facts_of(file, reading.model);
    if (!(facts.longest_side() > 0.0F)) {
        return {.problem = std::string{words_for(scan::ModelTrouble::kNothingInside)}};
    }
    const auto scale = PreviewAdvice::first_scale(facts);
    auto drawing = ModelUpload::run(device, reading.model);
    return {.model = {.facts = std::move(facts), .scale = scale, .drawing = std::move(drawing)},
            .source = std::make_shared<const scan::Model>(std::move(reading.model))};
}

}  // namespace vw::client
