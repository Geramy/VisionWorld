#include <VWScanMaker/Pictures/PictureFolder.hpp>

#include <VWScanMaker/Pictures/CameraList.hpp>
#include <VWScanMaker/Pictures/StereoPhoto.hpp>

#import <UniformTypeIdentifiers/UniformTypeIdentifiers.h>

namespace vw::scan {
namespace {

avatar::Vector3 vector3(simd_float3 v) {
    return {v.x, v.y, v.z};
}

}  // namespace

PictureFolder::PictureFolder(NSURL* photos, NSURL* pictures) : places_in_room_(read_camera_list(photos)) {
    NSArray<NSURL*>* files = [NSFileManager.defaultManager contentsOfDirectoryAtURL:photos
                                                         includingPropertiesForKeys:@[ NSURLContentTypeKey ]
                                                                            options:NSDirectoryEnumerationSkipsHiddenFiles
                                                                              error:nil];
    files = [files sortedArrayUsingComparator:^(NSURL* a, NSURL* b) {
        return [a.lastPathComponent localizedStandardCompare:b.lastPathComponent];
    }];
    for (NSURL* file in files) {
        UTType* type = nil;
        [file getResourceValue:&type forKey:NSURLContentTypeKey error:nil];
        if (![type conformsToType:UTTypeImage]) {
            continue;
        }
        @autoreleasepool {
            if (!add_photo(file, pictures)) {
                unreadable_.emplace_back(file.lastPathComponent.UTF8String);
            }
        }
    }
}

bool PictureFolder::add_photo(NSURL* photo, NSURL* pictures) {
    const std::optional<StereoPhoto> stereo = read_stereo_photo(photo);
    if (!stereo) {
        NSURL* to = [pictures URLByAppendingPathComponent:photo.lastPathComponent];
        const bool is_there = [NSFileManager.defaultManager copyItemAtURL:photo toURL:to error:nil];
        pictures_ += is_there ? 1 : 0;
        return is_there;
    }
    NSString* name = photo.lastPathComponent.stringByDeletingPathExtension;
    NSURL* left = [pictures URLByAppendingPathComponent:[name stringByAppendingString:@"_L.heic"]];
    NSURL* right = [pictures URLByAppendingPathComponent:[name stringByAppendingString:@"_R.heic"]];
    if (!write_one_picture(photo, stereo->left, stereo->focal_length, left) ||
        !write_one_picture(photo, stereo->right, stereo->focal_length, right)) {
        return false;
    }
    pictures_ += 2;
    pairs_.push_back({left.lastPathComponent.UTF8String, right.lastPathComponent.UTF8String, stereo->lens_distance});
    return true;
}

std::vector<PicturePair> PictureFolder::pairs() const {
    std::vector<PicturePair> found;
    for (const Pair& pair : pairs_) {
        const auto left = places_.find(pair.left);
        const auto right = places_.find(pair.right);
        if (left == places_.end() || right == places_.end()) {
            continue;
        }
        const simd_float3 up = simd_act(left->second.turn, simd_make_float3(0.0F, 1.0F, 0.0F));
        found.push_back({vector3(left->second.position), vector3(right->second.position), vector3(up),
                         pair.lens_distance});
    }
    return found;
}

std::vector<KnownCamera> PictureFolder::known_cameras() const {
    std::vector<KnownCamera> found;
    for (const auto& [picture, in_room] : places_in_room_) {
        if (const auto place = places_.find(picture); place != places_.end()) {
            found.push_back({vector3(place->second.position), in_room});
        }
    }
    return found;
}

}  // namespace vw::scan
