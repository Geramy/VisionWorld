#pragma once

#include <VWShared/Avatar/Vector3.hpp>

#import <Foundation/Foundation.h>

#include <map>
#include <string>

namespace vw::scan {

/// Where the phone took each picture, in metres with y up, by file name. Written by
/// projects/VWScan/src/Storage/CameraList.swift. Empty when there is no such list.
[[nodiscard]] std::map<std::string, avatar::Vector3> read_camera_list(NSURL* photos);

}  // namespace vw::scan
