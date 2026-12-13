#include <VWClientCore/Look/FigureCamera.hpp>

#include <gtest/gtest.h>

namespace vw::client {
namespace {

using Part = FigureCamera::Part;

TEST(FigureCameraTest, ShowsEveryoneFromHeadToToe) {
    for (const float top : {1.2F, 1.75F, 2.3F}) {
        for (const float aspect : {0.3F, 0.6F, 1.0F, 1.8F}) {
            FigureCamera camera;
            camera.advance(Part::Body, top, 0.0F);
            const auto view = camera.view(aspect);
            EXPECT_LT(view.height - view.half_height, 0.0F);
            EXPECT_GT(view.height + view.half_height, top);
            EXPECT_GT(view.half_width, 0.4F);
            EXPECT_NEAR(view.half_width, view.half_height * aspect, 1e-5F);
        }
    }
}

TEST(FigureCameraTest, ComesUpToTheFaceWithoutAJump) {
    constexpr float kTop = 1.8F;
    FigureCamera camera;
    camera.advance(Part::Body, kTop, 0.0F);
    auto before = camera.view(0.6F);
    for (int frame = 0; frame < 180; ++frame) {
        camera.advance(Part::Face, kTop, 1.0F / 90.0F);
        const auto view = camera.view(0.6F);
        EXPECT_LT(before.distance - view.distance, 0.15F);
        EXPECT_LE(view.half_height, before.half_height);
        before = view;
    }
    EXPECT_GT(before.height + before.half_height, kTop);
    EXPECT_LT(before.height - before.half_height, kTop - 0.28F);
    EXPECT_GT(before.height - before.half_height, kTop - 0.6F);
}

}  // namespace
}  // namespace vw::client
