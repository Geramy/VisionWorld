#pragma once

#import <Metal/Metal.h>

#include <map>
#include <string>
#include <vector>

namespace vw::frame_times {

/// Every pipeline that the code of the app makes, under the names of its shaders. The app knows
/// nothing of it, so a new shader is in here without a word from anybody.
class PipelineBook {
public:
    struct Entry {
        /// "land_vertex > kept_land_fragment", or the name of a kernel.
        std::string name{};
        /// Nil for a kernel.
        MTLRenderPipelineDescriptor* drawing = nil;
        id<MTLFunction> function = nil;
        /// With one even color for all that it covers.
        id<MTLRenderPipelineState> painted = nil;
        /// Adds its color to what is there, so that the chip cannot skip what is hidden by the next one.
        id<MTLRenderPipelineState> added = nil;
        /// The same with one even color, which is the least that its pixels can cost.
        id<MTLRenderPipelineState> added_even = nil;

        [[nodiscard]] bool is_transparent() const { return drawing.colorAttachments[0].blendingEnabled; }
    };

    /// From now on everything that `device` makes is written down. Can be called once.
    static PipelineBook& open(id<MTLDevice> device, id<MTLLibrary> library);

    /// Adds every shader of the library that no pipeline has used so far, each with the one that fits best by its
    /// name, so that none can be missing.
    void complete();

    /// Nullptr if it was made before the book was opened.
    [[nodiscard]] const Entry* find(id pipeline) const;
    /// In the order of their names.
    [[nodiscard]] std::vector<const Entry*> all() const;

private:
    PipelineBook(id<MTLDevice> device, id<MTLLibrary> library) : device_(device), library_(library) {}
    void add(id<MTLRenderPipelineState> made, MTLRenderPipelineDescriptor* from);
    void add(id<MTLComputePipelineState> made, id<MTLFunction> from);
    [[nodiscard]] id<MTLRenderPipelineState> make(MTLRenderPipelineDescriptor* from) const;
    [[nodiscard]] bool has(NSString* shader) const;
    bool pair(id<MTLFunction> vertex, id<MTLFunction> fragment);

    id<MTLDevice> device_;
    id<MTLLibrary> library_;
    /// By name, as several passes may make the same one.
    std::map<std::string, Entry> entries_;
    NSMapTable<id, NSString*>* names_ = [NSMapTable strongToStrongObjectsMapTable];
    bool is_own_ = false;
};

}  // namespace vw::frame_times
