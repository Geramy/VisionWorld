#pragma once

#include <VWClient/Render/ChosenPeople.hpp>
#include <VWClient/Render/PeopleSunlight.hpp>
#include <VWClient/Render/PipelineFactory.hpp>
#include <VWClient/Render/PlacedAvatar.hpp>
#include <VWClient/Render/FrameMemory.hpp>
#include <VWClient/Render/SkinRelief.hpp>
#include <VWClient/Render/ViewBounds.hpp>
#include <VWClient/Render/WornBones.hpp>
#include <VWClientCore/Body/Crowd.hpp>
#include <VWClientCore/Body/PersonalSpace.hpp>
#include <VWClientCore/Graphics/GraphicsChoice.hpp>
#include <VWShared/Packets/Movement/VWAvatarsPacket.hpp>

#include <algorithm>
#include <array>
#include <cstddef>
#include <optional>
#include <span>
#include <utility>
#include <vector>

namespace vw::client {

/// Draws people of skin, hair and cloth, moving as people do.
class PeoplePass {
public:
    static constexpr std::size_t kMaxPeople = packets::VWAvatarsPacket::kMaxInView;

    PeoplePass(const PipelineFactory& factory, id<MTLDevice> device, const PictureLibrary::Source& source);

    /// False until the people have been read from the app, and for ever when it has none.
    [[nodiscard]] bool is_ready() const { return !shelf_->models().empty(); }

    /// True when is_ready() will not change any more, and no other pictures are on their way.
    [[nodiscard]] bool has_looked() const { return shelf_.has_finished(); }

    [[nodiscard]] PeopleNotes notes() const { return shelf_->notes(); }
    /// Another one after choose() took other pictures.
    [[nodiscard]] const PeopleShelf& shelf() const { return *shelf_; }

    void carry(const SceneMove& move) { crowd_.carry(move); }

    /// How finely they are drawn from now on; see GraphicsChoice. Pictures in another size are
    /// read on another thread, and until then the old ones stay.
    void choose(const GraphicsChoice& graphics, bool has_fine_details) {
        crowd_.draw_as_near(graphics.nearness());
        close_up_people_ = has_fine_details ? graphics.close_up_people() : 0;
        if (shelf_.choose(static_cast<NSUInteger>(graphics.person_picture()))) {
            groups_.clear();
        }
    }

    /// Moves everybody on to the moment `shown_at`, in seconds. `people` are the nearest
    /// first, `eye` is the player's, and `bounds` is what both eyes see.
    template <typename Ground>
    void advance(std::span<const PlacedAvatar> people, const IGround<Ground>& ground, simd_float3 eye,
                 const ViewBounds& bounds, double shown_at) {
        gather(people, eye, bounds);
        crowd_.advance(people_, {eye.x, eye.y, eye.z}, ground, seconds_until(shown_at));
    }

    /// After advance() and before the picture.
    void prepare(id<MTLCommandBuffer> commands, const VWSceneUniforms& scene, FrameMemory& memory);
    void encode(id<MTLRenderCommandEncoder> encoder, bool is_painted) const;
    /// What blends with what is behind it, once all that is solid is drawn.
    void encode_soft(id<MTLRenderCommandEncoder> encoder, bool is_painted) const;

    /// The highest point of somebody's hair, in the order of advance(). Empty for those out of view.
    [[nodiscard]] const std::optional<simd_float3>& top_of(std::size_t index) const { return tops_[index]; }

    /// After prepare(): see there.
    [[nodiscard]] std::optional<Hanging> moved_onto(PlayerId player, std::size_t thing, avatar::Bone other) const {
        return worn_bones_.moved_onto(player, thing, other);
    }

private:
    enum class Finish {
        Plain,
        /// One of the few so near that pores and wet eyes can be seen.
        CloseUp,
        /// Light and dyes are worked out at the corners of triangles.
        Afar,
        /// Too close to the viewer to be solid, or blocked.
        Fading,
    };

    /// People with the same look, body and level, drawn together.
    struct Group {
        const PersonModel* model;
        const PersonBody* body;
        /// Null for the one that comes with the model.
        const PersonSkin* skin;
        std::size_t level;
        Finish finish;
        /// Without it there is no hair either, whose ends hang over the chest.
        bool has_head;
        std::vector<std::size_t> people;
        NSUInteger first = 0;
    };

    struct Look {
        /// Null for someone who has not chosen.
        const avatar::AvatarLook* look;
        float turned;
        bool has_head;
        /// More than 1 for someone heavy without a body of their own.
        float broader;
        std::span<const Hanging> hangings;
        const PersonSkin* skin;
    };

    void gather(std::span<const PlacedAvatar> people, simd_float3 eye, const ViewBounds& bounds);
    [[nodiscard]] float seconds_until(double shown_at) {
        constexpr double kLongestSeconds = 0.1;
        return static_cast<float>(std::clamp(shown_at - std::exchange(shown_at_, shown_at), 0.0, kLongestSeconds));
    }
    void form_groups();
    /// `others` are in view and nearer than this person.
    [[nodiscard]] Finish finish_of(std::size_t person, std::size_t level, std::size_t others) const;
    /// How many it wrote.
    [[nodiscard]] std::size_t write(FrameMemory& memory);
    void bind(id<MTLRenderCommandEncoder> encoder) const;
    void draw(id<MTLRenderCommandEncoder> encoder, id<MTLRenderPipelineState> pipeline,
              PersonModel::Part part, Finish finish) const;

    PaintablePipeline solid_;
    PaintablePipeline close_up_;
    PaintablePipeline cut_;
    PaintablePipeline thick_;
    PaintablePipeline soft_;
    PaintablePipeline afar_;
    PaintablePipeline afar_cut_;
    PaintablePipeline afar_soft_;
    id<MTLDepthStencilState> write_depth_;
    id<MTLDepthStencilState> test_depth_;
    /// One for each frame on its way, as the graphics chip also writes into them.
    std::array<id<MTLBuffer>, FrameMemory::kFramesInFlight> persons_;
    FrameMemory::Place bones_;
    FrameMemory::Place shapes_;
    WornBones worn_bones_;
    PeopleSunlight sunlight_;
    ChosenPeople shelf_;
    SkinRelief relief_;
    Crowd crowd_;
    /// So many at a time are drawn with the finest light and relief.
    std::size_t close_up_people_ = 2;
    PersonalSpace space_{PersonalSpace::Size::Off};
    std::vector<Crowd::Person> people_;
    std::vector<const PersonModel*> models_;
    std::vector<const PersonBody*> bodies_;
    std::vector<Look> looks_;
    /// How solid each of them is, from 0 to 1.
    std::vector<float> presences_;
    std::vector<std::optional<simd_float3>> tops_;
    std::vector<Group> groups_;
    double shown_at_ = 0.0;
    std::size_t slot_ = 0;
};

}  // namespace vw::client
