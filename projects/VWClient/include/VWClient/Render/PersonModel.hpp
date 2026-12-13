#pragma once

#include <VWClient/Render/PeopleShaderTypes.h>
#include <VWClient/Render/PersonBody.hpp>
#include <VWClient/Render/PersonSkin.hpp>
#include <VWClient/Render/PictureLibrary.hpp>
#include <VWClient/Render/PointColors.hpp>
#include <VWClientCore/Body/BuildRule.hpp>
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
    [[nodiscard]] std::size_t level_count() const { return levels_.size(); }
    /// The level of this person for one of Skeleton::kLevels. Files of before have fewer.
    [[nodiscard]] std::size_t level_for(std::size_t wanted) const {
        constexpr auto kLast = avatar::Skeleton::kLevels.size() - 1;
        return (wanted * (levels_.size() - 1) + kLast / 2) / kLast;
    }
    /// Whether the face and the joints of that level move its points. It has hands with fingers then.
    [[nodiscard]] bool has_shapes(std::size_t level) const { return levels_[level].moved_count > 0; }
    /// `own` when it was made for this look, and otherwise the body that comes with it.
    [[nodiscard]] const PersonBody& body_or(const PersonBody* own) const;
    /// Makes the eyes of the body that comes with it as high as those of the standard body.
    /// Who made themselves taller than that stays taller.
    [[nodiscard]] float scale() const;

    void learn_build(const BuildRule& rule) { build_ = rule; }
    /// For those who are drawn without a body of their own.
    [[nodiscard]] Build build_of(const avatar::AvatarLook& look) const { return build_.of(look); }

    /// Before the first dye() and bind().
    void learn_colors(const PersonFile& file, const PointColors& points);
    [[nodiscard]] const PersonColors& colors() const { return colors_; }

    /// For someone who has not chosen.
    void dye(VWPerson& person, const Outfit& outfit) const;
    /// `skin` is null for the one that comes with the look.
    void dye(VWPerson& person, const avatar::AvatarLook& look, const PersonSkin* skin = nullptr,
             std::size_t level = 0) const;

    [[nodiscard]] const std::vector<VWPersonSurface>& surfaces() const { return surfaces_; }

    /// For the draw() calls that follow. `skin` is null for the one that comes with the look.
    void bind(id<MTLRenderCommandEncoder> encoder, const PersonSkin* skin) const;
    /// For the level that is drawn next.
    void bind_level(id<MTLRenderCommandEncoder> encoder, const PersonBody& body, std::size_t level,
                    const PersonSkin* skin) const;

    enum class Part { Solid, Cut, Soft };
    void draw(id<MTLRenderCommandEncoder> encoder, const PersonBody& body, std::size_t level, Part part,
              NSUInteger first_person, NSUInteger person_count) const;

private:
    void bind_surfaces(id<MTLRenderCommandEncoder> encoder, const WornThings& worn,
                       const PersonSkin* skin) const;
    [[nodiscard]] VWPersonPicture picture(const std::string& name, PictureLibrary& library);

    PersonBody body_;
    std::vector<PersonFile::Level> levels_;
    id<MTLBuffer> starts_;
    id<MTLBuffer> moves_;
    id<MTLBuffer> indices_;
    std::vector<VWPersonSurface> surfaces_;
    id<MTLBuffer> drawn_surfaces_;
    PersonColors colors_;
    BuildRule build_;
    bool is_whole_ = true;
};

}  // namespace vw::client
