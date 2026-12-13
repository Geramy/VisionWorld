#include <VWFrameTimes/Heavy/HeavyLoads.hpp>

#include <VWClientCore/Timing/FrameTally.hpp>
#include <VWFrameTimes/Work/CountedCommands.hpp>
#include <VWFrameTimes/Work/Instructions.hpp>

#import <QuartzCore/QuartzCore.h>

#include <algorithm>
#include <chrono>
#include <format>
#include <map>
#include <thread>

namespace vw::frame_times {
namespace {

using client::FrameTally;

constexpr int kPicturesPerSecond = 90;
constexpr int kPictures = static_cast<int>(HeavyScene::kSeconds * kPicturesPerSecond);

}  // namespace

HeavyLoads::HeavyLoads(id<MTLDevice> device, id<MTLLibrary> library, NSURL* resources, client::RoutePicture::Size size)
    : queue_([device newCommandQueue]),
      models_(device, link_),
      skins_(std::make_shared<client::ImportedSkins>(link_)),
      picture_(device, library, resources, size) {}

void HeavyLoads::draw(id<MTLCommandBuffer> commands, const HeavyScene& scene, int picture) {
    *stop_ = scene.at(static_cast<float>(picture % kPictures) / kPicturesPerSecond);
    picture_.encode(commands, *stop_, client::FrameParts::all(), shown_at_ += 1.0 / kPicturesPerSecond);
}

void HeavyLoads::show(const HeavyScene& scene, int picture, Cost& cost) {
    @autoreleasepool {
        id<MTLCommandBuffer> commands = [queue_ commandBuffer];
        const auto started_at = CACurrentMediaTime();
        const auto before = Instructions::of_program();
        draw(commands, scene, picture);
        cost.instructions.push_back(static_cast<double>(Instructions::of_program() - before) / 1e3);
        cost.processor.push_back((CACurrentMediaTime() - started_at) * 1e3);
        [commands commit];
        [commands waitUntilCompleted];
        cost.graphics.push_back((commands.GPUEndTime - commands.GPUStartTime) * 1e3);
    }
}

void HeavyLoads::enter(const HeavyScene& scene) {
    if (scene_ == &scene) {
        return;
    }
    scene_ = &scene;
    stop_ = std::make_unique<client::RouteStop>(scene.at(0.0F));
    const bool has_imports = scene.built == HeavyScene::Built::TownOfImports;
    picture_.add({.town = has_imports                                       ? &town_.with_models()
                          : scene.built == HeavyScene::Built::SmallTown ? &town_.small()
                                                                        : &town_.plain(),
                  .models = has_imports ? &models_ : nullptr,
                  .skins = has_imports ? skins_ : nullptr,
                  .looks = has_imports ? std::span{town_.looks()} : std::span<const std::shared_ptr<const avatar::AvatarLook>>{}});
    // People appear, and other threads unpack models and skins, which nobody here can ask about.
    constexpr auto kPause = std::chrono::milliseconds{20};
    const auto wait = has_imports ? std::chrono::seconds{25} : std::chrono::seconds{3};
    Cost none;
    for (auto passed = std::chrono::milliseconds{}; passed < wait; passed += kPause) {
        static_cast<void>(town_.files().serve(*link_));
        show(scene, 0, none);
        std::this_thread::sleep_for(kPause);
    }
}

std::string HeavyLoads::count() {
    std::string table = "scene,thousand instructions,at most,draws,triangles,bytes\n";
    for (const auto& scene : kHeavyScenes) {
        enter(scene);
        Cost cost;
        for (int i = 0; i < kPictures; ++i) {
            show(scene, i, cost);
        }
        DrawnWork work;
        @autoreleasepool {
            id<MTLCommandBuffer> commands = [queue_ commandBuffer];
            draw(counted(commands, work), scene, kPictures / 2);
            [commands commit];
            [commands waitUntilCompleted];
        }
        table += std::format("{},{:.0f},{:.0f},{},{},{}\n", scene.name, FrameTally::percentile(cost.instructions, 0.5),
                             FrameTally::percentile(cost.instructions, 1.0), work.draws, work.triangles, work.bytes);
    }
    return table;
}

std::string HeavyLoads::time(int turns) {
    // Several pictures in one go, as a chip with little to do slows down.
    constexpr int kTogether = 4;
    std::map<const HeavyScene*, Cost> costs;
    for (const auto& scene : kHeavyScenes) {
        enter(scene);
        auto& cost = costs[&scene];
        for (int i = 0; i < turns * kPictures; i += kTogether) {
            @autoreleasepool {
                id<MTLCommandBuffer> commands = [queue_ commandBuffer];
                const auto started_at = CACurrentMediaTime();
                for (int k = 0; k < kTogether; ++k) {
                    draw(commands, scene, i + k);
                }
                cost.processor.push_back((CACurrentMediaTime() - started_at) * 1e3 / kTogether);
                [commands commit];
                [commands waitUntilCompleted];
                cost.graphics.push_back((commands.GPUEndTime - commands.GPUStartTime) * 1e3 / kTogether);
            }
        }
    }
    std::string table = "scene,graphics shortest,graphics middle,processor shortest,processor middle\n";
    for (const auto& scene : kHeavyScenes) {
        const auto& cost = costs[&scene];
        table += std::format("{},{:.3f},{:.3f},{:.3f},{:.3f}\n", scene.name, FrameTally::percentile(cost.graphics, 0.0),
                             FrameTally::percentile(cost.graphics, 0.5), FrameTally::percentile(cost.processor, 0.0),
                             FrameTally::percentile(cost.processor, 0.5));
    }
    return table;
}

std::string HeavyLoads::arrive() {
    constexpr int kPicturesForEach = 8;
    const auto& scene = *std::ranges::find(kHeavyScenes, HeavyScene::Built::Town, &HeavyScene::built);
    stop_ = std::make_unique<client::RouteStop>(scene.at(0.0F));
    scene_ = nullptr;
    client::ThingsMoment town;
    picture_.add({.town = &town});
    Cost before;
    for (int i = 0; i < 2 * kPicturesPerSecond; ++i) {
        show(scene, 0, before);
    }
    Cost first;
    Cost others;
    for (const auto& [square, things] : town_.plain().squares) {
        town.squares.emplace(square, things);
        show(scene, 0, first);
        for (int i = 1; i < kPicturesForEach; ++i) {
            show(scene, 0, others);
        }
    }
    return std::format("arriving,thousand instructions,at most,processor ms,at most ms\n"
                       "with a new square,{:.0f},{:.0f},{:.3f},{:.3f}\nbetween them,{:.0f},{:.0f},{:.3f},{:.3f}\n",
                       FrameTally::percentile(first.instructions, 0.5), FrameTally::percentile(first.instructions, 1.0),
                       FrameTally::percentile(first.processor, 0.5), FrameTally::percentile(first.processor, 1.0),
                       FrameTally::percentile(others.instructions, 0.5), FrameTally::percentile(others.instructions, 1.0),
                       FrameTally::percentile(others.processor, 0.5), FrameTally::percentile(others.processor, 1.0));
}

void HeavyLoads::save_pictures(NSURL* folder) {
    for (const auto& scene : kHeavyScenes) {
        enter(scene);
        Cost none;
        show(scene, kPictures / 2, none);
        picture_.targets().save(queue_, [folder URLByAppendingPathComponent:[NSString stringWithFormat:@"%s.png", scene.name]]);
    }
}

}  // namespace vw::frame_times
