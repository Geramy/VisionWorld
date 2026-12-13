#pragma once

#include <VWClient/Models/PackedShaderTypes.h>
#include <VWClient/Render/PictureLibrary.hpp>
#include <VWClientCore/Scene/SceneModel.hpp>
#include <VWScanCore/Pack/ModelFile.hpp>

#import <Metal/Metal.h>

#include <cstddef>
#include <vector>

namespace vw::client {

/// A model with its pictures in the shared library, ready to be drawn.
class PackedModel {
public:
    struct Group {
        NSUInteger first_corner = 0;
        NSUInteger corner_count = 0;
        VWSolidity solidity = VWSolid;
        bool has_two_sides = false;
    };

    struct Level {
        id<MTLBuffer> points;
        id<MTLBuffer> corners;
        std::vector<Group> groups;
    };

    /// The pages it names must be in the library already, by their FileName. The shelf of a missing one is
    /// VWPeopleNoPicture, and the model is drawn without it.
    PackedModel(id<MTLDevice> device, const scan::ModelFile& file, const PictureLibrary& library);

    /// The finest first.
    [[nodiscard]] const std::vector<Level>& levels() const { return levels_; }
    [[nodiscard]] id<MTLBuffer> materials() const { return materials_; }
    /// For the list of drawn things. At size 1 it fills a box of a metre on each side.
    [[nodiscard]] const SceneModel& in_scene() const { return in_scene_; }
    /// That the graphics chip reads, without its pictures.
    [[nodiscard]] std::size_t bytes() const;

private:
    std::vector<Level> levels_;
    id<MTLBuffer> materials_;
    SceneModel in_scene_;
};

}  // namespace vw::client
