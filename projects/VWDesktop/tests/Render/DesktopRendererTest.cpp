#include <VWDesktop/Render/DesktopRenderer.hpp>

#include <gtest/gtest.h>

#include <cstdint>
#include <filesystem>

namespace vw::desktop {
namespace {

TEST(DesktopRendererTest, RendersNonBlankCoastalIslandSceneAndWritesPpm) {
    DesktopRenderer renderer;
    DesktopConfig cfg{};
    cfg.width = 160;
    cfg.height = 90;
    ASSERT_TRUE(renderer.init(cfg, ""));
    EXPECT_FALSE(renderer.backend_name().empty());

    double ms = 0.0;
    ASSERT_TRUE(renderer.render(cfg.width, cfg.height, {-21.0F, 11.5F, -24.0F}, 0.75F, -0.16F, 0.0F, ms));
    const std::uint32_t* px = renderer.pixels();
    ASSERT_NE(px, nullptr);

    // Top row must contain bright blue sky; bottom-middle must contain green/brown island terrain.
    const std::uint32_t sky_px = px[cfg.width / 2];
    const std::uint32_t gnd_px = px[(cfg.height - 8) * cfg.width + cfg.width / 2];
    EXPECT_GT((sky_px >> 16U) & 0xFFU, 100U);
    EXPECT_NE(sky_px, gnd_px);

    const auto tmp = std::filesystem::temp_directory_path() / "vw_desktop_smoke_test.ppm";
    ASSERT_TRUE(DesktopRenderer::write_ppm(tmp.string(), px, cfg.width, cfg.height));
    EXPECT_GT(std::filesystem::file_size(tmp), static_cast<std::uintmax_t>(cfg.width * cfg.height * 3));
    std::filesystem::remove(tmp);
}

}  // namespace
}  // namespace vw::desktop
