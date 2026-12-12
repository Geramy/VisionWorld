#pragma once

#include <VWNexusNet/Desk/CodePlaces.hpp>

#include <VWShared/Core/Bytes.hpp>

#include <functional>
#include <optional>
#include <string>

namespace vw::nexus {

/// Decides who gets a code, and words the answer.
class CodeDesk {
public:
    /// An invite, or nothing when the network gives none.
    using Issue = std::function<std::optional<std::string>()>;

    struct Answer {
        /// An HTTP status. 429 asks the app to come back soon.
        int status;
        ByteBuffer body;
    };

    CodeDesk(Issue issue, const CodePlaces::Limits& limits);

    /// Nothing when all places are taken: ask again in a moment. `from` is a
    /// Neighbourhood. May take as long as the network does.
    [[nodiscard]] std::optional<Answer> ask(const std::string& from, CodePlaces::TimePoint now);

    /// For someone who cannot wait any longer.
    [[nodiscard]] static Answer come_back_soon();

private:
    Issue issue_;
    CodePlaces places_;
};

}  // namespace vw::nexus
