#import <VWScanMaker/Job/ScanJob.h>

#include <VWScanCore/Model/PlaceModel.hpp>
#include <VWScanCore/Model/WriteGlb.hpp>
#include <VWScanCore/Size/PlaceInRoom.hpp>
#include <VWScanCore/Size/RealSize.hpp>
#include <VWScanCore/Size/UpDirection.hpp>
#include <VWScanMaker/Model/ReadModel.hpp>
#include <VWScanMaker/Pictures/PictureFolder.hpp>

#include <algorithm>
#include <memory>
#include <vector>

using vw::avatar::Vector3;
using vw::scan::ModelLevel;

namespace {

NSError* trouble(NSString* words) {
    return [NSError errorWithDomain:@"VWScan" code:1 userInfo:@{NSLocalizedDescriptionKey : words}];
}

Vector3 extent(const ModelLevel& level) {
    Vector3 low = level.points.front();
    Vector3 high = low;
    for (const Vector3& p : level.points) {
        low = {std::min(low.x, p.x), std::min(low.y, p.y), std::min(low.z, p.z)};
        high = {std::max(high.x, p.x), std::max(high.y, p.y), std::max(high.z, p.z)};
    }
    return high - low;
}

}  // namespace

@implementation VWScanJob {
    std::unique_ptr<vw::scan::PictureFolder> _folder;
}

- (instancetype)initWithPhotos:(NSURL*)photos pictures:(NSURL*)pictures {
    if ((self = [super init])) {
        _folder = std::make_unique<vw::scan::PictureFolder>(photos, pictures);
        _report = @"";
    }
    return self;
}

- (NSInteger)pictureCount {
    return static_cast<NSInteger>(_folder->picture_count());
}

- (NSInteger)stereoCount {
    return static_cast<NSInteger>(_folder->stereo_count());
}

- (NSArray<NSString*>*)unreadable {
    NSMutableArray* names = [NSMutableArray array];
    for (const std::string& name : _folder->unreadable()) {
        [names addObject:@(name.c_str())];
    }
    return names;
}

- (void)setPosition:(simd_float3)position turn:(simd_quatf)turn ofPicture:(NSString*)name {
    _folder->set_place(name.UTF8String, {position, turn});
}

- (BOOL)writeModels:(NSArray<NSURL*>*)models toFile:(NSURL*)file height:(float)height error:(NSError**)error {
    std::vector<ModelLevel> levels;
    for (NSURL* model in models) {
        auto level = vw::scan::read_model(model);
        if (!level) {
            *error = trouble([NSString stringWithFormat:@"Cannot read %@", model.lastPathComponent]);
            return NO;
        }
        levels.push_back(std::move(*level));
    }
    NSString* how = [self placeModel:levels];
    if (height > 0.0F && !levels.empty()) {
        vw::scan::place_model(levels, height / extent(levels.front()).y, {0.0F, 1.0F, 0.0F});
        how = @"size from the height you gave";
    }
    const auto glb = vw::scan::write_glb(levels);
    if (!glb) {
        *error = trouble(@"The model has no surface");
        return NO;
    }
    const Vector3 size = extent(levels.front());
    _report = [NSString stringWithFormat:@"%.3f m wide, %.3f m high, %.3f m deep; %@", static_cast<double>(size.x),
                                         static_cast<double>(size.y), static_cast<double>(size.z), how];
    return [[NSData dataWithBytes:glb->data() length:glb->size()] writeToURL:file options:NSDataWritingAtomic error:error];
}

/// Uses the best that the photos know of the room. Returns what that was, in words.
- (NSString*)placeModel:(std::vector<ModelLevel>&)levels {
    if (const auto place = vw::scan::find_place(_folder->known_cameras())) {
        vw::scan::place_model(levels, place->metres_per_unit, place->up_in_model());
        return [NSString stringWithFormat:@"size from the places of the phone, which fit within %.1f cm",
                                          static_cast<double>(place->usual_error * 100.0F)];
    }
    const auto pairs = _folder->pairs();
    const Vector3 up = vw::scan::find_up(pairs).value_or(Vector3{0.0F, 1.0F, 0.0F});
    if (const auto size = vw::scan::find_real_size(pairs)) {
        vw::scan::place_model(levels, size->metres_per_unit, up);
        return [NSString stringWithFormat:@"size from %zu stereo pictures, which differ by %.1f%%", size->pairs,
                                          static_cast<double>(size->spread * 100.0F)];
    }
    vw::scan::place_model(levels, 1.0F, up);
    return @"size as Object Capture gave it: right only for pictures with depth";
}

@end
