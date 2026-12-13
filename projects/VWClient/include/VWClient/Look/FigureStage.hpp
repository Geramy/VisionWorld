#pragma once

#include <VWClient/Land/WorldGround.hpp>
#include <VWClient/Render/AvatarPass.hpp>
#include <VWClient/Render/PipelineFactory.hpp>
#include <VWClient/Render/SceneUniformRing.hpp>
#include <VWClient/View/ScreenPicture.hpp>
#include <VWClientCore/Look/DressingRoom.hpp>
#include <VWClientCore/Look/FigureCamera.hpp>
#include <VWClientCore/Look/Turntable.hpp>

#import <QuartzCore/QuartzCore.h>

#include <memory>
#include <string>

namespace vw::client {

/// Shows the figure of the dressing room in a window, with nothing around it, for someone who
/// is not in the world. One thread only.
class FigureStage {
public:
    FigureStage(id<MTLDevice> device, id<MTLLibrary> shaders, std::shared_ptr<DressingRoom> room);

    void draw(id<CAMetalDrawable> drawable, double shown_at, FigureCamera::Part part);

private:
    [[nodiscard]] VWSceneUniforms uniforms(const EyePicture& picture, const FigureCamera::View& view,
                                           float ground) const;

    std::shared_ptr<DressingRoom> room_;
    id<MTLCommandQueue> queue_;
    PipelineFactory pipelines_;
    ScreenPicture picture_;
    SceneUniformRing uniforms_;
    AvatarPass people_;
    WorldGround ground_;
    Turntable table_;
    std::string person_;
    FigureCamera::Part part_ = FigureCamera::Part::Body;
    FigureCamera camera_;
    /// Of the figure, from its soles.
    float top_ = 1.8F;
    double shown_at_ = 0.0;
};

}  // namespace vw::client
