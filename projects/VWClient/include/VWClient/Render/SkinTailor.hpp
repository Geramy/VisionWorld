#pragma once

#include <VWClient/Look/SkinPages.hpp>
#include <VWClient/Render/PersonModel.hpp>
#include <VWClient/Render/PersonSkin.hpp>
#include <VWClient/Render/PictureLibrary.hpp>
#include <VWClient/Render/SkinCanvas.hpp>
#include <VWClientCore/Body/PersonFile.hpp>
#include <VWClientCore/Look/SkinLayout.hpp>
#include <VWShared/Avatar/AvatarLook.hpp>

#import <Metal/Metal.h>

#include <atomic>
#include <cstdint>
#include <memory>
#include <optional>
#include <vector>

namespace vw::client {

/// Fits a painted skin onto one of the people, and shows people their skin to paint on. One
/// thread only, and not the one that draws.
class SkinTailor {
public:
    /// `folder` holds what tools/avatar/pack_people.py wrote.
    SkinTailor(id<MTLDevice> device, id<MTLLibrary> shaders, NSURL* folder)
        : canvas_(device, shaders), shaders_(shaders), folder_(folder) {}

    [[nodiscard]] SkinCanvas& canvas() { return canvas_; }

    /// Makes a skin of what somebody painted, once and for all who will see it. What is
    /// see-through shows the skin of the person in the look. `painted` is laid out as
    /// SkinTemplate and comes from the canvas. Empty for somebody whose skin is cut in another way.
    [[nodiscard]] std::optional<SkinPages> bake(const avatar::AvatarLook& look, id<MTLTexture> painted);

    /// Null for somebody whose skin is cut in another way, and for damaged pages. `model` is the
    /// one that the look is drawn with, and its pictures are in `library`, where the new ones go too.
    [[nodiscard]] std::shared_ptr<const PersonSkin> fit(const avatar::AvatarLook& look, const SkinPages& pages,
                                                        const PersonModel& model,
                                                        std::shared_ptr<PictureLibrary> library);

    /// The skin of the person in the look, in its colors and laid out as SkinTemplate. Empty for
    /// somebody whose skin is cut in another way. `left_out` is white where it shall be see-through.
    [[nodiscard]] std::optional<scan::Pixels> template_of(const avatar::AvatarLook& look, id<MTLTexture> left_out);

private:
    /// A person with the finest pictures of their skin, in the colors of the look.
    struct Usual {
        std::vector<SkinLayout::Piece> pieces;
        std::vector<id<MTLTexture>> pictures;
    };
    [[nodiscard]] std::optional<PersonFile> file_of(const avatar::AvatarLook& look) const;
    [[nodiscard]] Usual usual_of(const avatar::AvatarLook& look);
    [[nodiscard]] id<MTLTexture> cut_of(const Usual& usual, const SkinLayout::Area& cut, id<MTLTexture> painted,
                                        NSUInteger side);
    /// How many times as bright the skin is, on average, as the one that the person came with.
    /// The body stands for all of it.
    [[nodiscard]] simd_float3 brighter(const std::vector<SkinLayout::Piece>& pieces, id<MTLTexture> body,
                                       const PersonModel& model, const PictureLibrary& library,
                                       const SkinMesh& mesh);

    SkinCanvas canvas_;
    id<MTLLibrary> shaders_;
    NSURL* folder_;
    /// So that each picture has another name.
    /// Of all tailors, as they may put their pictures into the same library.
    static inline std::atomic<std::uint64_t> made_{0};
};

}  // namespace vw::client
