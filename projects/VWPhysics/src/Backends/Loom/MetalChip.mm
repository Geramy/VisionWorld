#include <VWPhysics/Backends/Loom/MetalChip.hpp>

#import <Foundation/Foundation.h>
#import <Metal/Metal.h>

#include <algorithm>
#include <array>
#include <cstdint>
#include <utility>
#include <vector>

namespace vw::physics {
namespace {

/// A kernel of Loom takes one block, which starts with the address of a table with the
/// address of each piece of memory.
using Root = std::array<std::uint64_t, 4>;
using Table = std::array<std::uint64_t, 24>;
constexpr std::size_t kMostLaunches = 8192;
/// What is not there by then comes too late.
constexpr std::uint64_t kLatestMilliseconds = 50;

}  // namespace

struct MetalChip::Inside {
    std::string folder;
    id<MTLDevice> device;
    id<MTLCommandQueue> queue;
    id<MTLResidencySet> residents;
    id<MTLBuffer> tables;
    std::vector<id<MTLBuffer>> memory;
    std::vector<id<MTLComputePipelineState>> kernels;
    /// What is being written down, and what was sent last.
    id<MTLCommandBuffer> next;
    id<MTLComputeCommandEncoder> encoder;
    id<MTLCommandBuffer> sent;
    /// Counts up as the chip finishes what was sent.
    id<MTLSharedEvent> done;
    id<MTLFence> fence;
    std::uint64_t sent_count = 0;
    std::size_t launches = 0;
    std::size_t table_cursor = 0;
    std::unique_ptr<MetalRtAccel> rt_accel;
    bool has_new_memory = false;
    bool rt_resources_bound = false;
    bool has_failed = false;

    void begin() {
        if (std::exchange(has_new_memory, false)) {
            [residents commit];
            [residents requestResidency];
        }
        next = [queue commandBufferWithUnretainedReferences];
        encoder = [next computeCommandEncoderWithDispatchType:MTLDispatchTypeConcurrent];
        rt_resources_bound = false;
    }
};

MetalChip::MetalChip(std::string folder) : inside_(std::make_unique<Inside>()) {
    auto& in = *inside_;
    in.folder = std::move(folder);
    in.device = MTLCreateSystemDefaultDevice();
    if (![in.device supportsFamily:MTLGPUFamilyApple8]) {
        in.device = nil;
        return;
    }
    in.queue = [in.device newCommandQueue];
    in.residents = [in.device newResidencySetWithDescriptor:[MTLResidencySetDescriptor new]
                                                      error:nil];
    in.done = [in.device newSharedEvent];
    in.fence = [in.device newFence];
    if (in.queue == nil || in.residents == nil || in.done == nil || in.fence == nil) {
        in.device = nil;
        return;
    }
    [in.queue addResidencySet:in.residents];
    in.rt_accel = std::make_unique<MetalRtAccel>((__bridge void*)in.device, (__bridge void*)in.queue,
                                                 (__bridge void*)in.residents);
    const auto tables = do_take(kMostLaunches * sizeof(Table), MemoryUse::FromProcessor);
    in.tables = tables.data != nullptr ? in.memory[tables.number] : nil;
}

MetalChip::~MetalChip() {
    [inside_->encoder endEncoding];
    [inside_->sent waitUntilCompleted];
}

bool MetalChip::do_is_ready() const { return inside_->device != nil && inside_->tables != nil; }

ChipMemory MetalChip::do_take(std::size_t bytes, MemoryUse /*use*/) {
    auto& in = *inside_;
    id<MTLBuffer> buffer = [in.device newBufferWithLength:bytes
                                                  options:MTLResourceStorageModeShared |
                                                          MTLResourceHazardTrackingModeUntracked];
    if (buffer == nil) {
        return {};
    }
    [in.residents addAllocation:buffer];
    in.has_new_memory = true;
    in.memory.push_back(buffer);
    return {buffer.contents, bytes, buffer.gpuAddress,
            static_cast<std::uint32_t>(in.memory.size() - 1)};
}

void MetalChip::do_give_back(const ChipMemory& memory) {
    auto& in = *inside_;
    if (memory.data == nullptr) {
        return;
    }
    [in.residents removeAllocation:in.memory[memory.number]];
    in.memory[memory.number] = nil;
}

KernelId MetalChip::do_load(std::string_view name) {
    auto& in = *inside_;
    const std::string kernel{name};
    id<MTLLibrary> library = nil;
    if ([in.device supportsFamily:MTLGPUFamilyApple10]) {
        const auto apple10 = in.folder + "/" + kernel + ".apple10.metallib";
        library = [in.device newLibraryWithURL:[NSURL fileURLWithPath:@(apple10.c_str())] error:nil];
    }
    if (library == nil) {
        const auto metal = in.folder + "/" + kernel + ".metallib";
        library = [in.device newLibraryWithURL:[NSURL fileURLWithPath:@(metal.c_str())] error:nil];
    }
    if (library == nil) {
        const auto candidate = in.folder + "/" + kernel + ".metal";
        if (NSString* src = [NSString stringWithContentsOfFile:@(candidate.c_str())
                                                      encoding:NSUTF8StringEncoding error:nil]) {
            MTLCompileOptions* opts = [MTLCompileOptions new];
            opts.languageVersion = MTLLanguageVersion3_1;
            opts.mathMode = MTLMathModeSafe;
            NSError* err = nil;
            library = [in.device newLibraryWithSource:src options:opts error:&err];
            if (err != nil && library == nil) {
                NSLog(@"MetalChip compile %s failed: %@", candidate.c_str(), err.localizedDescription);
            }
        }
    }
    id<MTLFunction> function = [library newFunctionWithName:@(kernel.c_str())];
    id<MTLComputePipelineState> pipeline =
        function != nil ? [in.device newComputePipelineStateWithFunction:function error:nil] : nil;
    if (pipeline == nil) {
        return KernelId::None;
    }
    in.kernels.push_back(pipeline);
    return static_cast<KernelId>(in.kernels.size() - 1);
}

void MetalChip::do_launch(KernelId kernel, std::span<const ChipMemory> memory,
                          const Workgroups& groups, Order order) {
    auto& in = *inside_;
    if (memory.size() > std::tuple_size_v<Table> || in.launches >= kMostLaunches) {
        in.has_failed = true;
        return;
    }
    if (in.next == nil) {
        in.begin();
    } else if (order == Order::AfterAll) {
        // Concurrent encoder buffer barrier synchronizes all prior buffer writes (including
        // untracked residency-set buffers) without tearing down the compute encoder.
        [in.encoder memoryBarrierWithScope:MTLBarrierScopeBuffers];
    }
    const std::size_t slot = in.table_cursor;
    in.table_cursor = (in.table_cursor + 1U) % kMostLaunches;
    auto& table = static_cast<Table*>(in.tables.contents)[slot];
    std::ranges::transform(memory, table.begin(), &ChipMemory::address);
    const Root root{in.tables.gpuAddress + slot * sizeof(Table)};
    if (in.rt_accel && in.rt_accel->has_tlas() && !in.rt_resources_bound) {
        in.rt_accel->encode_resources((__bridge void*)in.encoder);
        in.rt_resources_bound = true;
    }
    ++in.launches;
    [in.encoder setComputePipelineState:in.kernels[static_cast<std::size_t>(kernel)]];
    [in.encoder setBytes:root.data() length:sizeof root atIndex:0];
    [in.encoder dispatchThreadgroups:MTLSizeMake(groups.count, 1, 1)
               threadsPerThreadgroup:MTLSizeMake(groups.lanes, 1, 1)];
}

void MetalChip::do_send() {
    auto& in = *inside_;
    [in.encoder endEncoding];
    if (!in.has_failed && in.next != nil) {
        in.sent = in.next;
        [in.sent encodeSignalEvent:in.done value:++in.sent_count];
        [in.sent commit];
    }
    in.next = nil;
    in.encoder = nil;
    in.launches = 0;
}

bool MetalChip::do_is_idle() const {
    return inside_->sent == nil || inside_->sent.status >= MTLCommandBufferStatusCompleted;
}

bool MetalChip::do_finish() {
    auto& in = *inside_;
    if (std::exchange(in.has_failed, false)) {
        return false;
    }
    if (in.sent == nil) {
        return true;
    }
    // Sleeping until the event comes is faster than looking and yielding: macOS lets a thread
    // that yields wait for milliseconds when the cores are busy.
    if (![in.done waitUntilSignaledValue:in.sent_count timeoutMS:kLatestMilliseconds]) {
        return false;
    }
    [in.sent waitUntilCompleted];
    return in.sent.status == MTLCommandBufferStatusCompleted;
}

double MetalChip::do_milliseconds() const {
    const auto& sent = inside_->sent;
    return sent != nil && do_is_idle() ? (sent.GPUEndTime - sent.GPUStartTime) * 1.0e3 : 0.0;
}

void* MetalChip::native_buffer(const ChipMemory& memory) const {
    const auto& mem = inside_->memory;
    if (memory.data == nullptr || memory.number >= mem.size()) {
        return nullptr;
    }
    return (__bridge void*)mem[memory.number];
}

void* MetalChip::done_event() const { return (__bridge void*)inside_->done; }

std::uint64_t MetalChip::done_value() const { return inside_->sent_count; }

bool MetalChip::wait_value(std::uint64_t value) const {
    if (value == 0U || inside_->done == nil) { return true; }
    if (inside_->done.signaledValue >= value) { return true; }
    return [inside_->done waitUntilSignaledValue:value timeoutMS:kLatestMilliseconds];
}

bool MetalChip::has_hardware_rt() const { return inside_->rt_accel && inside_->rt_accel->is_supported(); }

bool MetalChip::sync_rt_blas(std::span<const MeshTriangle> tris, std::span<const RtBlasSlice> slices) {
    return inside_->rt_accel && inside_->rt_accel->sync_blas(tris, slices, inside_->has_new_memory);
}

ChipMemory MetalChip::sync_rt_tlas(std::span<const RtInstanceDesc> instances) {
    return inside_->rt_accel ? inside_->rt_accel->sync_tlas(instances, inside_->has_new_memory) : ChipMemory{};
}

}  // namespace vw::physics
