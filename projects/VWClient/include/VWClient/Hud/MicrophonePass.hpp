#pragma once

#include <VWClient/Hud/PlayerHud.hpp>
#include <VWClient/Hud/RoundButtonPass.hpp>
#include <VWClient/Render/PipelineFactory.hpp>
#include <VWClient/Voice/MicrophoneLook.hpp>
#include <VWClientCore/Hud/ButtonGroup.hpp>

#include <optional>

namespace vw::client {

/// Draws the button of the microphone, in a bar beside the first one, and else behind all. While the microphone is
/// on it never rests or hides, so that nobody wonders whether others hear them. It is amber
/// until they do.
class MicrophonePass {
public:
    MicrophonePass(const PipelineFactory& factory, id<MTLDevice> device);

    /// Call before encode().
    /// `is_covered` is true while something else stands where the row is.
    void prepare(PlayerHud& hud, const MicrophoneLook& look, bool is_covered);
    void encode(id<MTLRenderCommandEncoder> encoder, const PlayerHud& hud,
                const MicrophoneLook& look) const;

    /// Where it is in the player's room, as last prepared.
    [[nodiscard]] const ButtonGroup::Place& place() const { return place_; }

private:
    RoundButtonPass drawing_;
    ButtonGroup::Place place_;
    bool is_drawn_ = false;
    struct Wish {
        bool operator==(const Wish&) const = default;

        bool is_in_row = true;
        bool is_in_bar = false;
        bool is_always_shown = false;
    };
    [[nodiscard]] static Wish wish(const PlayerHud& hud, const MicrophoneLook& look);
    /// As it was last hung.
    std::optional<Wish> hung_;
};

}  // namespace vw::client
