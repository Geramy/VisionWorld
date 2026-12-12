#pragma once

#include <VWClient/Render/PeopleShaderTypes.h>
#include <VWClientCore/Body/Outfit.hpp>
#include <VWClientCore/Body/PersonFile.hpp>

#import <Metal/Metal.h>

#include <span>
#include <vector>

namespace vw::client {

/// One look that many people may have, ready for the graphics chip.
class PersonModel {
public:
    /// Finds a texture by its name. Nil when there is none.
    using FindTexture = id<MTLTexture> (^)(NSString* name);

    PersonModel(id<MTLDevice> device, const PersonFile& file, FindTexture find);

    /// Says whether all textures were there.
    [[nodiscard]] bool is_whole() const { return is_whole_; }
    [[nodiscard]] const BodyShape& shape() const { return shape_; }
    [[nodiscard]] std::size_t level_count() const { return levels_.size(); }
    /// Makes the eyes as high as those of the standard body, as nobody's height is known
    /// to the server yet.
    [[nodiscard]] float scale() const;

    void dye(const Outfit& outfit, std::span<simd_float3, VWPeoplePieces> dyes) const;

    /// For the draw() calls that follow.
    void bind(id<MTLRenderCommandEncoder> encoder) const;
    /// For the level that is drawn next. `with_face` moves the points of the face.
    void bind_level(id<MTLRenderCommandEncoder> encoder, std::size_t level, bool with_face) const;

    enum class Part { Solid, Cut, Soft };
    void draw(id<MTLRenderCommandEncoder> encoder, std::size_t level, Part part, NSUInteger first_person,
              NSUInteger person_count) const;

private:
    [[nodiscard]] unsigned int texture(const std::string& name, FindTexture find);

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
    std::vector<PersonFile::Piece> pieces_;
    std::vector<id<MTLTexture>> textures_;
    bool is_whole_ = true;
};

}  // namespace vw::client
