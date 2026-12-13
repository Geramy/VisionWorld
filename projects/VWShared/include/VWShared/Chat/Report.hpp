#pragma once

#include <VWShared/Chat/Message.hpp>
#include <VWShared/Core/Ids.hpp>

#include <cstddef>
#include <cstdint>
#include <vector>

namespace vw::chat {

/// The numbers are stored, so never change what one means.
enum class ReportReason : std::uint8_t {
    Insults = 1,
    Threats = 2,
    Sexual = 3,
    /// Someone who may be a child is in danger.
    Children = 4,
    Advertising = 5,
    Other = 6,
    /// The name they chose.
    Name = 7,
    /// What they do, as following someone around.
    Behaviour = 8,
};

/// Someone tells those who run the world about another person, with or without messages.
struct Report {
    [[nodiscard]] bool operator==(const Report&) const = default;

    static constexpr std::size_t kMostMessages = 10;

    /// Who wrote the messages, or owns the thing.
    PersonId person{};
    ReportReason reason = ReportReason::Other;
    /// As they came from the server, with their seals.
    std::vector<Message> messages{};
    /// What they put on land and the report is about, if it is about such a thing.
    ThingId thing{};
};

}  // namespace vw::chat
