#include <VWFrameTimes/Shaders/ShaderFacts.hpp>

#include <array>
#include <format>
#include <set>

namespace vw::frame_times {
namespace {

const std::array kCounts{
    @"Instruction count",        @"ALU instruction count",           @"FP32 instruction count",
    @"FP16 instruction count",   @"Branch instruction count",        @"Texture reads instruction count",
    @"Temporary register count", @"Spilled bytes"};

/// The option that asks for them, found by trying.
constexpr auto kAsk = static_cast<MTLPipelineOption>(1 << 18);

NSDictionary* facts_of(id reflection) {
    @try {
        return [reflection valueForKey:@"performanceStatistics"];
    } @catch (NSException*) {
        return nil;
    }
}

}  // namespace

std::string ShaderFacts::table(id<MTLDevice> device, const PipelineBook& book) {
    std::string table = "shader,instructions,arithmetic,full precision,half precision,branches,texture reads,registers,spilled bytes\n";
    std::set<std::string> known;
    bool has_facts = false;
    const auto add = [&](NSString* name, NSDictionary* facts) {
        if (!known.insert(name.UTF8String).second) {
            return;
        }
        has_facts |= facts.count > 0;
        table += name.UTF8String;
        for (NSString* count : kCounts) {
            table += std::format(",{}", [facts[count] longValue]);
        }
        table += "\n";
    };
    for (const auto* entry : book.all()) {
        if (entry->drawing != nil) {
            MTLRenderPipelineReflection* reflection = nil;
            [[maybe_unused]] id<MTLRenderPipelineState> made =
                [device newRenderPipelineStateWithDescriptor:entry->drawing options:kAsk reflection:&reflection error:nil];
            NSDictionary* facts = facts_of(reflection);
            add(entry->drawing.vertexFunction.name, facts[@"Vertex Shader"]);
            add(entry->drawing.fragmentFunction.name, facts[@"Fragment Shader"]);
        } else {
            MTLComputePipelineReflection* reflection = nil;
            [[maybe_unused]] id<MTLComputePipelineState> made =
                [device newComputePipelineStateWithFunction:entry->function options:kAsk reflection:&reflection error:nil];
            NSDictionary* facts = facts_of(reflection);
            NSDictionary* own = facts[@"Compute Shader"];
            add(entry->function.name, own != nil ? own : facts);
        }
    }
    return has_facts ? table : table + "# All are 0, as this Mac does not tell what its compiler knows\n";
}

}  // namespace vw::frame_times
