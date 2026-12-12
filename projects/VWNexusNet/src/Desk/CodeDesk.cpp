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

CodeDesk::CodeDesk(Issue issue, const CodePlaces::Limits& limits)
    : issue_(std::move(issue)), places_(limits) {}

std::optional<CodeDesk::Answer> CodeDesk::ask(const std::string& from, CodePlaces::TimePoint now) {
    switch (places_.ask(from, now)) {
        case CodePlaces::Verdict::No:
            return come_back_soon();
        case CodePlaces::Verdict::Later:
            return std::nullopt;
        case CodePlaces::Verdict::Yes:
            break;
    }
    const auto invite = issue_();
    if (!invite) {
        places_.give_back();
        return Answer{kUnavailable, {}};
    }
    Answer answer{kOk, {}};
    flatbuffers::FlatBufferBuilder builder;
    const auto text = builder.CreateString(*invite);
    packets::TablePayload<wire::WorldCode>::append(builder, wire::CreateWorldCode(builder, text),
                                                   answer.body);
    return answer;
}

CodeDesk::Answer CodeDesk::come_back_soon() {
    return {kTooMany, {}};
}

}  // namespace vw::nexus
