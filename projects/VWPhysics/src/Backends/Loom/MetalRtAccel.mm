#include <VWPhysics/Backends/Loom/MetalRtAccel.hpp>

#import <Foundation/Foundation.h>
#import <Metal/Metal.h>

#include <cstring>
#include <vector>

namespace vw::physics {
namespace {

id<MTLAccelerationStructure> build_accel(id<MTLDevice> dev, id<MTLCommandQueue> queue,
                                         MTLAccelerationStructureDescriptor* desc,
                                         __strong id<MTLBuffer>& scratch_cache) {
    const MTLAccelerationStructureSizes sizes = [dev accelerationStructureSizesWithDescriptor:desc];
    id<MTLAccelerationStructure> accel =
        [dev newAccelerationStructureWithSize:sizes.accelerationStructureSize];
    if (accel == nil) { return nil; }
    if (scratch_cache == nil || scratch_cache.length < sizes.buildScratchBufferSize) {
        scratch_cache = [dev newBufferWithLength:std::max<NSUInteger>(sizes.buildScratchBufferSize, 4096U)
                                         options:MTLResourceStorageModePrivate];
    }
    if (scratch_cache == nil) { return nil; }
    id<MTLCommandBuffer> cb = [queue commandBuffer];
    id<MTLAccelerationStructureCommandEncoder> enc = [cb accelerationStructureCommandEncoder];
    [enc buildAccelerationStructure:accel descriptor:desc scratchBuffer:scratch_cache scratchBufferOffset:0];
    [enc endEncoding];
    [cb commit];
    [cb waitUntilCompleted];
    return cb.status == MTLCommandBufferStatusCompleted ? accel : nil;
}

}  // namespace

struct MetalRtAccel::Impl {
    id<MTLDevice> device = nil;
    id<MTLCommandQueue> queue = nil;
    id<MTLResidencySet> residents = nil;
    id<MTLBuffer> scratch = nil;
    id<MTLBuffer> inst_buf = nil;
    std::vector<id<MTLAccelerationStructure>> blases;
    std::vector<id<MTLBuffer>> blas_verts;
    id<MTLAccelerationStructure> tlas = nil;
    bool supported = false;
};

MetalRtAccel::MetalRtAccel(void* device, void* queue, void* residency_set)
    : impl_(std::make_unique<Impl>()) {
    impl_->device = (__bridge id<MTLDevice>)device;
    impl_->queue = (__bridge id<MTLCommandQueue>)queue;
    impl_->residents = (__bridge id<MTLResidencySet>)residency_set;
    impl_->supported = impl_->device != nil && impl_->queue != nil &&
                       impl_->device.supportsRaytracing &&
                       [impl_->device supportsFamily:MTLGPUFamilyApple9];
}

MetalRtAccel::~MetalRtAccel() {
    if (!impl_ || impl_->residents == nil) { return; }
    if (impl_->tlas != nil) { [impl_->residents removeAllocation:impl_->tlas]; }
    for (id<MTLAccelerationStructure> b : impl_->blases) {
        if (b != nil) { [impl_->residents removeAllocation:b]; }
    }
}

bool MetalRtAccel::is_supported() const { return impl_ && impl_->supported; }
void* MetalRtAccel::tlas_object() const { return impl_ ? (__bridge void*)impl_->tlas : nullptr; }

bool MetalRtAccel::has_tlas() const { return impl_ && impl_->tlas != nil; }

bool MetalRtAccel::sync_blas(std::span<const MeshTriangle> tris,
                             std::span<const RtBlasSlice> slices,
                             bool& residency_dirty) {
    if (!is_supported()) { return false; }
    auto& in = *impl_;
    // Rebuild only if slice count shrank; otherwise incrementally append newly added BLAS slices!
    if (slices.size() < in.blases.size()) {
        for (id<MTLAccelerationStructure> b : in.blases) {
            if (b != nil) { [in.residents removeAllocation:b]; }
        }
        in.blases.clear();
        in.blas_verts.clear();
        residency_dirty = true;
    }
    for (std::size_t i = in.blases.size(); i < slices.size(); ++i) {
        const auto& sl = slices[i];
        if (sl.tri_count <= 0 || sl.tri_offset < 0 ||
            static_cast<std::size_t>(sl.tri_offset + sl.tri_count) > tris.size()) {
            return false;
        }
        const std::size_t tc = static_cast<std::size_t>(sl.tri_count);
        std::vector<float> verts;
        verts.reserve(tc * 9U);
        for (std::size_t t = 0U; t < tc; ++t) {
            const auto& tri = tris[static_cast<std::size_t>(sl.tri_offset) + t];
            verts.push_back(tri.a.x); verts.push_back(tri.a.y); verts.push_back(tri.a.z);
            verts.push_back(tri.a.x + tri.e1.x); verts.push_back(tri.a.y + tri.e1.y); verts.push_back(tri.a.z + tri.e1.z);
            verts.push_back(tri.a.x + tri.e2.x); verts.push_back(tri.a.y + tri.e2.y); verts.push_back(tri.a.z + tri.e2.z);
        }
        id<MTLBuffer> vbuf = [in.device newBufferWithBytes:verts.data()
                                                    length:verts.size() * sizeof(float)
                                                   options:MTLResourceStorageModeShared];
        if (vbuf == nil) { return false; }
        MTLAccelerationStructureTriangleGeometryDescriptor* geom =
            [MTLAccelerationStructureTriangleGeometryDescriptor descriptor];
        geom.vertexBuffer = vbuf;
        geom.vertexStride = 12;
        geom.triangleCount = tc;
        MTLPrimitiveAccelerationStructureDescriptor* desc =
            [MTLPrimitiveAccelerationStructureDescriptor descriptor];
        desc.geometryDescriptors = @[ geom ];
        id<MTLAccelerationStructure> blas = build_accel(in.device, in.queue, desc, in.scratch);
        if (blas == nil) { return false; }
        [in.residents addAllocation:blas];
        in.blases.push_back(blas);
        in.blas_verts.push_back(vbuf);
        residency_dirty = true;
    }
    return true;
}

ChipMemory MetalRtAccel::sync_tlas(std::span<const RtInstanceDesc> instances,
                                   bool& residency_dirty) {
    if (!is_supported() || instances.empty() || impl_->blases.empty()) { return {}; }
    auto& in = *impl_;
    const std::size_t bytes = instances.size() * sizeof(MTLAccelerationStructureInstanceDescriptor);
    if (in.inst_buf == nil || in.inst_buf.length < bytes) {
        in.inst_buf = [in.device newBufferWithLength:std::max<std::size_t>(bytes, 256U)
                                             options:MTLResourceStorageModeShared];
    }
    if (in.inst_buf == nil) { return {}; }
    auto* dst = static_cast<MTLAccelerationStructureInstanceDescriptor*>(in.inst_buf.contents);
    for (std::size_t i = 0U; i < instances.size(); ++i) {
        const auto& src = instances[i];
        auto& d = dst[i];
        std::memset(&d, 0, sizeof(d));
        d.transformationMatrix.columns[0] = {src.columns[0], src.columns[1], src.columns[2]};
        d.transformationMatrix.columns[1] = {src.columns[3], src.columns[4], src.columns[5]};
        d.transformationMatrix.columns[2] = {src.columns[6], src.columns[7], src.columns[8]};
        d.transformationMatrix.columns[3] = {src.columns[9], src.columns[10], src.columns[11]};
        d.options = MTLAccelerationStructureInstanceOptionOpaque;
        d.mask = src.mask;
        d.accelerationStructureIndex =
            src.blas_index < in.blases.size() ? src.blas_index : 0U;
    }
    NSMutableArray<id<MTLAccelerationStructure>>* list =
        [NSMutableArray arrayWithCapacity:in.blases.size()];
    for (id<MTLAccelerationStructure> b : in.blases) { [list addObject:b]; }
    MTLInstanceAccelerationStructureDescriptor* desc =
        [MTLInstanceAccelerationStructureDescriptor descriptor];
    desc.instancedAccelerationStructures = list;
    desc.instanceCount = instances.size();
    desc.instanceDescriptorBuffer = in.inst_buf;
    id<MTLAccelerationStructure> next_tlas = build_accel(in.device, in.queue, desc, in.scratch);
    if (next_tlas == nil) { return {}; }
    if (in.tlas != nil) { [in.residents removeAllocation:in.tlas]; }
    in.tlas = next_tlas;
    [in.residents addAllocation:in.tlas];
    residency_dirty = true;
    return {reinterpret_cast<void*>(1), 8U, in.tlas.gpuResourceID._impl, 0U};
}

void MetalRtAccel::encode_resources(void* compute_encoder) const {
    if (!impl_ || impl_->tlas == nil || compute_encoder == nullptr) { return; }
    id<MTLComputeCommandEncoder> enc = (__bridge id<MTLComputeCommandEncoder>)compute_encoder;
    [enc useResource:impl_->tlas usage:MTLResourceUsageRead];
    for (id<MTLAccelerationStructure> b : impl_->blases) {
        [enc useResource:b usage:MTLResourceUsageRead];
    }
}

}  // namespace vw::physics
