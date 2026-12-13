#pragma once

#include <VWClient/Performance/RoutePicture.hpp>
#include <VWFrameTimes/Heavy/HeavyScene.hpp>
#include <VWFrameTimes/Heavy/HeavyTown.hpp>

#import <Metal/Metal.h>

#include <memory>
#include <string>
#include <vector>

namespace vw::frame_times {

/// Draws each HeavyScene with the code of the app, and says what a picture of it costs.
class HeavyLoads {
public:
    HeavyLoads(id<MTLDevice> device, id<MTLLibrary> library, NSURL* resources, client::RoutePicture::Size size);

    /// Counts only, so the Mac may be busy. A table with commas.
    [[nodiscard]] std::string count();
    /// Milliseconds, and needs a quiet Mac.
    [[nodiscard]] std::string time(int turns);
    /// What the pictures cost while the town comes, one square of 128 m after the other.
    [[nodiscard]] std::string arrive();
    void save_pictures(NSURL* folder);

private:
    struct Cost {
        std::vector<double> graphics;
        std::vector<double> processor;
        std::vector<double> instructions;
    };

    /// Everything that the scene shows is there afterwards, as after some seconds in the world.
    void enter(const HeavyScene& scene);
    void draw(id<MTLCommandBuffer> commands, const HeavyScene& scene, int picture);
    /// One picture alone, until it is done.
    void show(const HeavyScene& scene, int picture, Cost& cost);

    id<MTLCommandQueue> queue_;
    const HeavyTown town_;
    std::shared_ptr<client::FileLink> link_ = std::make_shared<client::FileLink>();
    client::ImportedModels models_;
    std::shared_ptr<client::ImportedSkins> skins_;
    client::RoutePicture picture_;
    /// The same object as long as the scene is the same, as RoutePicture begins anew with another.
    std::unique_ptr<client::RouteStop> stop_;
    const HeavyScene* scene_ = nullptr;
    double shown_at_ = 0.0;
};

}  // namespace vw::frame_times
