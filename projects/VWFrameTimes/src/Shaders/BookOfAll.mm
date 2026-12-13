#include <VWFrameTimes/Shaders/PipelineBook.hpp>

#include <algorithm>
#include <vector>

// How PipelineBook finds the shaders that nothing in the measured views uses.

namespace vw::frame_times {
namespace {

std::size_t shared_letters(NSString* one, NSString* other) {
    return [one commonPrefixWithString:other options:NSLiteralSearch].length;
}

}  // namespace

bool PipelineBook::has(NSString* shader) const {
    return std::ranges::any_of(entries_, [&](const auto& named) {
        const auto& entry = named.second;
        return [entry.function.name isEqualToString:shader] || [entry.drawing.vertexFunction.name isEqualToString:shader] ||
               [entry.drawing.fragmentFunction.name isEqualToString:shader];
    });
}

bool PipelineBook::pair(id<MTLFunction> vertex, id<MTLFunction> fragment) {
    // Numbers of places that can be looked at are whole, all else is a color.
    for (const auto format : {MTLPixelFormatBGRA8Unorm_sRGB, MTLPixelFormatR8Uint}) {
        MTLRenderPipelineDescriptor* descriptor = [MTLRenderPipelineDescriptor new];
        descriptor.vertexFunction = vertex;
        descriptor.fragmentFunction = fragment;
        descriptor.colorAttachments[0].pixelFormat = format;
        descriptor.depthAttachmentPixelFormat = MTLPixelFormatDepth32Float;
        descriptor.inputPrimitiveTopology = MTLPrimitiveTopologyClassTriangle;
        descriptor.maxVertexAmplificationCount = 2;
        if (id<MTLRenderPipelineState> made = make(descriptor)) {
            add(made, descriptor);
            return true;
        }
    }
    return false;
}

void PipelineBook::complete() {
    NSMutableArray<id<MTLFunction>>* vertices = [NSMutableArray array];
    NSMutableArray<id<MTLFunction>>* fragments = [NSMutableArray array];
    for (NSString* name in library_.functionNames) {
        id<MTLFunction> function = [library_ newFunctionWithName:name];
        if (function.functionType == MTLFunctionTypeVertex) {
            [vertices addObject:function];
        } else if (function.functionType == MTLFunctionTypeFragment) {
            [fragments addObject:function];
        } else if (function.functionType == MTLFunctionTypeKernel && !has(name)) {
            [[maybe_unused]] id made = [device_ newComputePipelineStateWithFunction:function error:nil];
        }
    }
    const auto add_all = [&](NSArray<id<MTLFunction>>* missing, NSArray<id<MTLFunction>>* others, bool is_vertex) {
        for (id<MTLFunction> function in missing) {
            if (has(function.name)) {
                continue;
            }
            NSArray<id<MTLFunction>>* nearest =
                [others sortedArrayUsingComparator:^NSComparisonResult(id<MTLFunction> a, id<MTLFunction> b) {
                    return [@(shared_letters(b.name, function.name)) compare:@(shared_letters(a.name, function.name))];
                }];
            for (id<MTLFunction> other in nearest) {
                if (is_vertex ? pair(function, other) : pair(other, function)) {
                    break;
                }
            }
        }
    };
    add_all(fragments, vertices, false);
    add_all(vertices, fragments, true);
}

}  // namespace vw::frame_times
