#pragma once

#include <VWClient/Render/PeopleShaderTypes.h>
#include <VWClient/Render/PictureLibrary.hpp>
#include <VWClient/Render/PointColors.hpp>
#include <VWClientCore/Body/Outfit.hpp>
#include <VWClientCore/Body/PersonFile.hpp>
#include <VWClientCore/Look/PersonColors.hpp>

#import <Metal/Metal.h>

#include <span>
#include <vector>

namespace vw::client {

/// One look that many people may have, ready for the graphics chip.
class PersonModel {
public:
    /// Adds its pictures to the library.
    PersonModel(id<MTLDevice> device, const PersonFile& file, PictureLibrary& library);

    /// Says whether all pictures were there.
    [[nodiscard]] bool is_whole() const { return is_whole_; }
    [[nodiscard]] const BodyShape& shape() const { return shape_; }
    [[nodiscard]] std::size_t level_count() const { return levels_.size(); }
    /// Makes the eyes as high as those of the standard body, as nobody's height is known
    /// to the server yet.
    [[nodiscard]] float scale() const;

    /// The highest point of the hair above the head, in the rest pose.
    [[nodiscard]] avatar::Vector3 top() const;

    /// Before the first dye().
    void learn_colors(const PersonFile& file, const PointColors& points);
    [[nodiscard]] const PersonColors& colors() const { return colors_; }

    /// For someone who has not chosen.
    void dye(VWPerson& person, const Outfit& outfit) const;
    void dye(VWPerson& person, const avatar::AvatarLook& look) const;

    /// For the draw() calls that follow.
    void bind(id<MTLRenderCommandEncoder> encoder) const;
    /// For the level that is drawn next. `with_shapes` moves the points of the face and at the joints.
    void bind_level(id<MTLRenderCommandEncoder> encoder, std::size_t level, bool with_shapes) const;

    enum class Part { Solid, Cut, Soft };
    void draw(id<MTLRenderCommandEncoder> encoder, std::size_t level, Part part, NSUInteger first_person,
              NSUInteger person_count) const;

private:
    [[nodiscard]] VWPersonPicture picture(const std::string& name, PictureLibrary& library);

    BodyShape shape_;
    std::vector<PersonFile::Level> levels_;
    simd_float3 low_;
    simd_float3 size_;
    float move_size_;
    id<MTLBuffer> points_;
    id<MTLBuffer> starts_;
    id<MTLBuffer> moves_;
    id<MTLBuffer> indices_;
    std::vector<VWPersonSurface> surfaces_;
    PersonColors colors_;
    bool is_whole_ = true;
};

}  // namespace vw::client
