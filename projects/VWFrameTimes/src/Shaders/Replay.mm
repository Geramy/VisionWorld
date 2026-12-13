#include <VWFrameTimes/Shaders/Replay.hpp>

#include <algorithm>
#include <map>
#include <utility>

namespace vw::frame_times {
namespace {

using Kind = RecordedCall::Kind;

id<MTLDepthStencilState> depth_state(id<MTLDevice> device, MTLCompareFunction compare) {
    MTLDepthStencilDescriptor* descriptor = [MTLDepthStencilDescriptor new];
    descriptor.depthCompareFunction = compare;
    return [device newDepthStencilStateWithDescriptor:descriptor];
}

bool has_pipeline(const RecordedStep& step, const PipelineBook& book, const Replay::Choice& choice) {
    return std::ranges::any_of(step.calls, [&](const RecordedCall& call) {
        const auto* entry = call.kind == Kind::Pipeline ? book.find(call.state) : nullptr;
        return entry != nullptr && choice(*entry) != Replay::Look::LeftOut;
    });
}

}  // namespace

Replay::Replay(id<MTLDevice> device, const PipelineBook& book, std::vector<RecordedStep> steps)
    : book_(book),
      steps_(std::move(steps)),
      always_(depth_state(device, MTLCompareFunctionAlways)),
      in_front_(depth_state(device, MTLCompareFunctionGreaterEqual)),
      fence_([device newFence]) {}

void Replay::encode(id<MTLCommandBuffer> commands, const Choice& choice) const { encode(commands, {.choice = choice}); }

void Replay::encode_only(id<MTLCommandBuffer> commands, const PipelineBook::Entry& entry, Look look, int times) const {
    encode(commands, {.choice = [&](const auto& other) { return &other == &entry ? look : Look::LeftOut; },
                      .times = times});
}

void Replay::encode_seen(id<MTLCommandBuffer> commands, const PipelineBook::Entry& entry, id<MTLBuffer> count) const {
    encode(commands, {.choice = [&](const auto& other) { return &other == &entry ? Look::Counted : Look::LeftOut; },
                      .is_seen_only = true,
                      .count = count});
}

void Replay::encode_covered(id<MTLCommandBuffer> commands, const PipelineBook::Entry& entry,
                            id<MTLBuffer> count) const {
    encode(commands, {.choice = [&](const auto& other) { return &other == &entry ? Look::EveryPixel : Look::LeftOut; },
                      .count = count});
}

void Replay::encode(id<MTLCommandBuffer> commands, const Order& order) const {
    for (const auto& step : steps_) {
        if (step.kind == RecordedStep::Kind::Copy || !has_pipeline(step, book_, order.choice)) {
            continue;
        }
        if (step.kind == RecordedStep::Kind::Render) {
            render(commands, step, order);
        } else {
            compute(commands, step, order);
        }
    }
}

void Replay::render(id<MTLCommandBuffer> commands, const RecordedStep& step, const Order& order) const {
    MTLRenderPassDescriptor* pass = [step.pass copy];
    pass.visibilityResultBuffer = order.count;
    if (order.is_seen_only) {
        pass.depthAttachment.loadAction = MTLLoadActionLoad;
    }
    id<MTLRenderCommandEncoder> encoder = [commands renderCommandEncoderWithDescriptor:pass];
    [encoder waitForFence:fence_ beforeStages:MTLRenderStageVertex];
    if (order.count != nil) {
        [encoder setVisibilityResultMode:MTLVisibilityResultModeCounting offset:0];
    }
    for (int time = 0; time < order.times; ++time) {
        auto look = Look::LeftOut;
        id<MTLDepthStencilState> depth = nil;
        bool is_depth_old = true;
        for (const auto& call : step.calls) {
            if (call.kind == Kind::Pipeline) {
                const auto* entry = book_.find(call.state);
                look = entry == nullptr ? Look::LeftOut : order.choice(*entry);
                id<MTLRenderPipelineState> changed = look == Look::Painted          ? entry->painted
                                                     : look == Look::EveryPixel     ? entry->added
                                                     : look == Look::EveryPixelEven ? entry->added_even
                                                                                    : nil;
                [encoder setRenderPipelineState:changed != nil ? changed : call.state];
                is_depth_old = true;
                if (look == Look::OnlyCorners) {
                    [encoder setScissorRect:{0, 0, 1, 1}];
                }
            } else if (call.kind == Kind::Depth) {
                depth = call.state;
                is_depth_old = true;
            } else if (call.kind != Kind::Draw) {
                [call.call invokeWithTarget:encoder];
            } else if (look != Look::LeftOut) {
                if (std::exchange(is_depth_old, false)) {
                    id<MTLDepthStencilState> changed = look == Look::EveryPixel || look == Look::EveryPixelEven ? always_
                                                       : order.is_seen_only     ? in_front_
                                                                                : depth;
                    if (changed != nil && pass.depthAttachment.texture != nil) {
                        [encoder setDepthStencilState:changed];
                    }
                }
                [call.call invokeWithTarget:encoder];
            }
        }
    }
    [encoder updateFence:fence_ afterStages:MTLRenderStageFragment];
    [encoder endEncoding];
}

void Replay::compute(id<MTLCommandBuffer> commands, const RecordedStep& step, const Order& order) const {
    id<MTLComputeCommandEncoder> encoder = [commands computeCommandEncoder];
    [encoder waitForFence:fence_];
    for (int time = 0; time < order.times; ++time) {
        bool is_left_out = true;
        for (const auto& call : step.calls) {
            if (call.kind == Kind::Pipeline) {
                const auto* entry = book_.find(call.state);
                is_left_out = entry == nullptr || order.choice(*entry) == Look::LeftOut;
            }
            if (call.kind != Kind::Dispatch || !is_left_out) {
                [call.call invokeWithTarget:encoder];
            }
        }
    }
    [encoder updateFence:fence_];
    [encoder endEncoding];
}

std::vector<Replay::Work> Replay::works() const {
    std::map<const PipelineBook::Entry*, Work> found;
    for (const auto& step : steps_) {
        const PipelineBook::Entry* entry = nullptr;
        for (const auto& call : step.calls) {
            if (call.kind == Kind::Pipeline) {
                entry = book_.find(call.state);
            } else if ((call.kind == Kind::Draw || call.kind == Kind::Dispatch) && entry != nullptr) {
                auto& work = found.try_emplace(entry, Work{.entry = entry}).first->second;
                work.points += call.points;
                ++work.draws;
            }
        }
    }
    std::vector<Work> works;
    for (const auto& [entry, work] : found) {
        works.push_back(work);
    }
    std::ranges::sort(works, {}, [](const Work& work) { return work.entry->name; });
    return works;
}

}  // namespace vw::frame_times
