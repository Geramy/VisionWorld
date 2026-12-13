#include <VWFrameTimes/Models/ModelTimes.hpp>

#include <VWClient/Models/PageBlocks.hpp>
#include <VWClient/Performance/RouteView.hpp>
#include <VWClient/Things/ThingShaderTypes.h>
#include <VWClientCore/Timing/FrameTally.hpp>
#include <VWFrameTimes/Work/CountedCommands.hpp>

#include <algorithm>
#include <array>
#include <bit>
#include <chrono>
#include <cmath>
#include <format>
#include <numbers>
#include <random>

namespace vw::frame_times {
namespace {

using client::FrameTally;

/// Straight ahead is to the north, where nothing stands.
constexpr client::RouteStop kPlace{.name = "models", .x = 0, .z = 0, .yaw = 0, .pitch = 0, .people = 0, .is_walking = false};

simd_float3 eye() {
    return client::RouteView::world_from_head(kPlace).columns[3].xyz;
}

client::SceneView view_of(const VWSceneUniforms& uniforms, client::EyeTargets::Size size) {
    const auto& views = uniforms.views;
    const std::array eyes{std::bit_cast<client::SceneView::Matrix>(views[0].projection_from_world),
                          std::bit_cast<client::SceneView::Matrix>(views[1].projection_from_world)};
    const auto up = simd_transpose(views[0].projection_from_world).columns[1].xyz;
    return {{eye().x, eye().y, eye().z}, std::span{eyes}, simd_length(up) * static_cast<float>(size.height) / 2.0F};
}

}  // namespace

ModelTimes::ModelTimes(id<MTLDevice> device, id<MTLLibrary> library, client::EyeTargets::Size size)
    : queue_([device newCommandQueue]),
      size_(size),
      targets_(device, size),
      pass_(client::PipelineFactory{device, library, client::EyeTargets::formats()}),
      memory_(device),
      uniforms_(client::RouteView::uniforms(kPlace, client::FrameParts::all(), size)),
      view_(view_of(uniforms_, size)),
      fence_([device newFence]) {}

std::vector<client::SceneThing> ModelTimes::things_of(const ModelCase& what) const {
    const auto at = eye();
    const auto thing = [&](float right, float up, float ahead, float wide, float high) {
        return client::SceneThing{.place = {at.x + right, at.y + up, at.z - ahead}, .size = {wide, high, wide}};
    };
    if (what.where == ModelCase::Where::Near) {
        return {thing(0.0F, 0.0F, 3.5F, 4.0F, 4.0F)};
    }
    if (what.where == ModelCase::Where::WholeView) {
        constexpr float kMetres = 2.0F;
        const auto wide = 2.0F * kMetres * std::tan(50.0F * std::numbers::pi_v<float> / 180.0F);
        auto sheet = thing(0.0F, 0.0F, kMetres, wide, wide * static_cast<float>(size_.height) / static_cast<float>(size_.width));
        sheet.size.z = 0.1F;
        return {sheet};
    }
    constexpr std::size_t kInARow = 10;
    std::vector<client::SceneThing> things;
    if (what.where == ModelCase::Where::Square) {
        constexpr float kSide = 32.0F;
        constexpr float kEyeAboveMiddle = 1.1F;
        std::minstd_rand random{7};
        std::uniform_real_distribution<float> share{0.0F, 1.0F};
        for (std::size_t i = 0; i < what.things; ++i) {
            const auto right = (share(random) - 0.5F) * kSide;
            things.push_back(thing(right, -kEyeAboveMiddle, 1.0F + share(random) * kSide, 1.0F, 1.0F));
            things.back().model = static_cast<std::uint32_t>(i % what.models);
        }
        return things;
    }
    for (std::size_t i = 0; i < what.things; ++i) {
        const auto ahead = 3.0F + static_cast<float>(i / kInARow);
        const auto right = (static_cast<float>(i % kInARow) - 4.5F) * 0.2F * ahead;
        things.push_back(thing(right, (0.08F * static_cast<float>(i / kInARow) - 0.8F), ahead, 1.0F, 1.0F));
        things.back().model = static_cast<std::uint32_t>(i % what.models);
    }
    return things;
}

std::unique_ptr<ModelTimes::Entry> ModelTimes::make(const ModelCase& what) const {
    constexpr std::uint32_t kSmall = 128;
    auto entry = std::make_unique<Entry>(what, queue_.device);
    const SampleModel sample{what.model};
    for (std::size_t i = 0; i < sample.pages().size(); ++i) {
        const ByteBuffer empty(scan::ModelFile::page_bytes(kSmall));
        static_cast<void>(entry->library.add(
            sample.pages()[i], client::PageBlocks::texture(queue_.device, empty, kSmall, i < what.model.pages)));
    }
    entry->library.publish();
    entry->pages = std::make_unique<PageShelf>(queue_, what.page_side, what.model.pages, what.model.has_slopes);
    for (std::size_t i = 0; i < what.models; ++i) {
        auto model = std::make_unique<const client::PackedModel>(queue_.device, sample.file(), entry->library);
        const auto number = entry->list.models().add(model->in_scene());
        entry->models.emplace(number, std::move(model));
    }
    entry->list.fill(entry->list.add(), things_of(what));
    return entry;
}

double ModelTimes::encode(id<MTLCommandBuffer> commands, Entry* entry) {
    memory_.begin_frame(commands);
    id<MTLRenderCommandEncoder> encoder = targets_.begin(commands, uniforms_);
    [encoder waitForFence:fence_ beforeStages:MTLRenderStageVertex];
    const auto start = std::chrono::steady_clock::now();
    if (entry != nullptr) {
        entry->list.look(view_);
        const auto drawn = memory_.take<client::SceneInstance>(entry->list.count());
        entry->list.write(drawn.values);
        entry->library.bind(encoder);
        entry->pages->bind(encoder);
        drawn.place.bind_to_vertices(encoder, VWBufferIndexThings);
        for (const auto& group : entry->list.groups()) {
            pass_.encode(encoder, *entry->models.at(group.model), group);
        }
        for (const auto& group : entry->list.groups()) {
            pass_.encode_see_through(encoder, *entry->models.at(group.model), group);
        }
    }
    const std::chrono::duration<double, std::milli> needed = std::chrono::steady_clock::now() - start;
    [encoder updateFence:fence_ afterStages:MTLRenderStageFragment];
    [encoder endEncoding];
    return needed.count();
}

double ModelTimes::time(Entry* entry) {
    constexpr int kPictures = 8;
    @autoreleasepool {
        id<MTLCommandBuffer> commands = nil;
        NSMutableArray<id<MTLCommandBuffer>>* sent = [NSMutableArray array];
        for (int i = 0; i < kPictures; ++i) {
            commands = [queue_ commandBuffer];
            const auto needed = encode(commands, entry);
            if (entry != nullptr) {
                entry->processor.push_back(needed);
            }
            [commands commit];
            [sent addObject:commands];
        }
        [commands waitUntilCompleted];
        // The first ones wake the chip up.
        const auto from = sent[2].GPUEndTime;
        return (commands.GPUEndTime - from) * 1000.0 / (kPictures - 3);
    }
}

std::string ModelTimes::run(int turns, NSURL* folder) {
    std::string table =
        "group,case,things,triangles,draws,share of the view,chip best,chip half,processor best,processor half,megabytes\n";
    const auto cases = ModelCase::all();
    for (auto first = cases.begin(); first != cases.end();) {
        const auto last = std::find_if(first, cases.end(), [&](const auto& other) { return other.group != first->group; });
        std::vector<std::unique_ptr<Entry>> entries;
        std::transform(first, last, std::back_inserter(entries), [&](const auto& what) { return make(what); });
        std::vector<double> nothing;
        for (int turn = 0; turn < turns; ++turn) {
            nothing.push_back(time(nullptr));
            for (auto& entry : entries) {
                entry->graphics.push_back(time(entry.get()));
            }
        }
        for (auto& entry : entries) {
            table += row(*entry, FrameTally::percentile(nothing, 0.0), folder);
        }
        table += std::format("{},nothing,0,0,0,0,{:.3f},{:.3f},0,0,0\n", first->group, FrameTally::percentile(nothing, 0.0),
                             FrameTally::percentile(nothing, 0.5));
        first = last;
    }
    return table;
}

std::string ModelTimes::row(Entry& entry, double nothing, NSURL* folder) {
    DrawnWork work;
    @autoreleasepool {
        id<MTLCommandBuffer> commands = [queue_ commandBuffer];
        encode(counted(commands, work), &entry);
        [commands commit];
        [commands waitUntilCompleted];
    }
    const auto pixels = targets_.read(queue_);
    std::size_t covered = 0;
    for (std::size_t i = 0; i < pixels.size(); i += 4) {
        covered += (pixels[i] | pixels[i + 1] | pixels[i + 2]) != 0 ? 1 : 0;
    }
    if (folder != nil) {
        NSString* file = [NSString stringWithFormat:@"%s, %s.png", entry.what.group.c_str(), entry.what.name.c_str()];
        targets_.save(queue_, [folder URLByAppendingPathComponent:file]);
    }
    auto bytes = entry.pages->bytes();
    for (const auto& [number, model] : entry.models) {
        bytes += model->bytes();
    }
    return std::format("{},{},{},{},{},{:.2f},{:.3f},{:.3f},{:.4f},{:.4f},{:.1f}\n", entry.what.group, entry.what.name,
                       entry.list.count(), work.triangles, work.draws,
                       4.0 * static_cast<double>(covered) / static_cast<double>(pixels.size()),
                       FrameTally::percentile(entry.graphics, 0.0) - nothing,
                       FrameTally::percentile(entry.graphics, 0.5) - nothing,
                       FrameTally::percentile(entry.processor, 0.0), FrameTally::percentile(entry.processor, 0.5),
                       static_cast<double>(bytes) / 1e6);
}

}  // namespace vw::frame_times
