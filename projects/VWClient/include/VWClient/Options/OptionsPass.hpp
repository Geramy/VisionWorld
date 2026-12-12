#pragma once

#include <VWClient/Options/OptionsLink.hpp>
#include <VWClient/Options/OptionsMoment.hpp>
#include <VWClient/Render/GazeAreas.hpp>
#include <VWClient/Render/PipelineFactory.hpp>

#include <optional>

namespace vw::client {

/// Draws the options of a thing beside it, and lets the headset light up the row that the
/// player looks at.
class OptionsPass {
public:
    /// `link` must outlive this.
    OptionsPass(const PipelineFactory& factory, id<MTLDevice> device, OptionsLink& link);

    /// In the space of the player's room; see FlatSpaces.
    void encode(id<MTLRenderCommandEncoder> encoder, const std::optional<OptionsMoment>& options);

    void add_rows(GazeAreas& areas, const std::optional<OptionsMoment>& options) const;

private:
    void take_picture();
    [[nodiscard]] bool is_painted(const std::optional<OptionsMoment>& options) const {
        return options && options->number == number_;
    }

    id<MTLDevice> device_;
    id<MTLRenderPipelineState> pipeline_;
    id<MTLDepthStencilState> depth_;
    OptionsLink& link_;
    id<MTLTexture> picture_;
    std::uint32_t number_ = 0;
};

}  // namespace vw::client
