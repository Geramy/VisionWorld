#include <VWScanMaker/Pictures/CameraList.hpp>

#include <cmath>

namespace vw::scan {
namespace {

constexpr int kFormat = 1;

template <typename Kind>
Kind* as(Class kind, id value) {
    return [value isKindOfClass:kind] ? static_cast<Kind*>(value) : nil;
}

}  // namespace

std::map<std::string, avatar::Vector3> read_camera_list(NSURL* photos) {
    std::map<std::string, avatar::Vector3> places;
    NSData* data = [NSData dataWithContentsOfURL:[photos URLByAppendingPathComponent:@"cameras.json"]];
    if (data == nil) {
        return places;
    }
    NSDictionary* list = as<NSDictionary>(NSDictionary.class, [NSJSONSerialization JSONObjectWithData:data options:0 error:nil]);
    if (as<NSNumber>(NSNumber.class, list[@"format"]).intValue != kFormat) {
        return places;
    }
    for (id entry in as<NSArray>(NSArray.class, list[@"cameras"])) {
        NSDictionary* camera = as<NSDictionary>(NSDictionary.class, entry);
        NSString* file = as<NSString>(NSString.class, camera[@"file"]);
        NSArray* at = as<NSArray>(NSArray.class, camera[@"position"]);
        if (file == nil || at.count != 3 || as<NSNumber>(NSNumber.class, at[0]) == nil ||
            as<NSNumber>(NSNumber.class, at[1]) == nil || as<NSNumber>(NSNumber.class, at[2]) == nil) {
            continue;
        }
        const avatar::Vector3 place{[at[0] floatValue], [at[1] floatValue], [at[2] floatValue]};
        if (std::isfinite(place.x) && std::isfinite(place.y) && std::isfinite(place.z)) {
            places[file.UTF8String] = place;
        }
    }
    return places;
}

}  // namespace vw::scan
