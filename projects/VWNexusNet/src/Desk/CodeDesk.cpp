#include <VWNexusNet/Desk/CodeDesk.hpp>

#include <VWSchemas/nexus/WorldCode_generated.h>
#include <VWShared/Packets/Core/TablePayload.hpp>

#include <utility>

namespace vw::nexus {
namespace {

constexpr int kOk = 200;
constexpr int kTooMany = 429;
constexpr int kUnavailable = 503;

}  // namespace

CodeDesk::CodeDesk(Issue issue, const Limits& limits)
    : issue_(std::move(issue)),
      per_address_({limits.per_address_per_minute, limits.per_address_per_minute}),
      together_({limits.per_minute, limits.per_minute}) {}

CodeDesk::Answer CodeDesk::ask(const std::string& address) {
    if (!per_address_.allow(address)) {
        return {kTooMany, {}};
    }
    if (!together_.allow("everyone")) {
        return {kUnavailable, {}};
    }
    const std::scoped_lock lock{issuing_};
    const auto invite = issue_();
    if (!invite) {
        return {kUnavailable, {}};
    }
    Answer answer{kOk, {}};
    flatbuffers::FlatBufferBuilder builder;
    const auto text = builder.CreateString(*invite);
    packets::TablePayload<wire::WorldCode>::append(builder, wire::CreateWorldCode(builder, text),
                                                   answer.body);
    return answer;
}

}  // namespace vw::nexus
