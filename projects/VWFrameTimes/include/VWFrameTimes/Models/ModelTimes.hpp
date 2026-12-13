#pragma once

#include <VWClient/Models/PackedPass.hpp>
#include <VWClient/Performance/EyeTargets.hpp>
#include <VWClient/Render/FrameMemory.hpp>
#include <VWClientCore/Scene/SceneList.hpp>
#include <VWClientCore/Scene/SceneView.hpp>
#include <VWFrameTimes/Models/ModelCase.hpp>
#include <VWFrameTimes/Models/PageShelf.hpp>

#import <Metal/Metal.h>

#include <map>
#include <memory>
#include <span>
#include <string>
#include <vector>

namespace vw::frame_times {

/// What imported models cost both chips, each alone before nothing, drawn by the code of the app.
/// The limits of an import and docs/create/Fast.md come from it.
class ModelTimes {
public:
    ModelTimes(id<MTLDevice> device, id<MTLLibrary> library, client::EyeTargets::Size size);

    /// A table in which times are in milliseconds for one picture. Saves a picture of each case in `folder` unless that is nil.
    [[nodiscard]] std::string run(int turns, NSURL* folder);

private:
    /// A case with all that it draws.
    struct Entry {
        Entry(const ModelCase& of, id<MTLDevice> device) : what(of), library(device, {.folder = nil}) {}

        ModelCase what;
        client::PictureLibrary library;
        client::SceneList list{};
        std::map<std::uint32_t, std::unique_ptr<const client::PackedModel>> models{};
        std::unique_ptr<PageShelf> pages{};
        std::vector<double> graphics{};
        std::vector<double> processor{};
    };

    [[nodiscard]] std::unique_ptr<Entry> make(const ModelCase& what) const;
    [[nodiscard]] std::vector<client::SceneThing> things_of(const ModelCase& what) const;
    /// Returns the milliseconds that the processor needed. Draws nothing without an entry.
    double encode(id<MTLCommandBuffer> commands, Entry* entry);
    /// The graphics chip's milliseconds for one picture, one after the other.
    [[nodiscard]] double time(Entry* entry);
    [[nodiscard]] std::string row(Entry& entry, double nothing, NSURL* folder);

    id<MTLCommandQueue> queue_;
    client::EyeTargets::Size size_;
    client::EyeTargets targets_;
    client::PackedPass pass_;
    client::FrameMemory memory_;
    VWSceneUniforms uniforms_;
    client::SceneView view_;
    /// So that the points of a picture wait for the pixels of the one before, and times add up.
    id<MTLFence> fence_;
};

}  // namespace vw::frame_times
