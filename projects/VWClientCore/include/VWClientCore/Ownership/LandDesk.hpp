#pragma once

#include <VWClientCore/Ownership/LandLink.hpp>
#include <VWClientCore/Ownership/LandNews.hpp>
#include <VWSchemas/common/Space_generated.h>
#include <VWShared/Land/LandRequest.hpp>
#include <VWShared/Land/Refusal.hpp>

#include <cstdint>
#include <functional>
#include <map>
#include <optional>
#include <utility>

namespace vw::client {

/// Asks about the land that the player points at, and for changes of it. It must be the
/// only one that asks through its link, on one thread.
class LandDesk {
public:
    /// The refusal is empty when the change is done.
    using Outcome =
        std::function<void(const land::LandRequest&, const std::optional<land::Refusal>&)>;

    /// `link` must outlive this.
    LandDesk(LandLink& link, Outcome on_outcome)
        : link_(link), on_outcome_(std::move(on_outcome)) {}

    /// The answer to an earlier question no longer matters then.
    void ask(const wire::WorldPosition& place) { question_ = link_.ask(place); }
    /// The answer to the last question no longer matters.
    void forget() { question_.reset(); }
    /// The answer to the last question, once.
    [[nodiscard]] std::optional<LandNews> take_news();

    void request(const land::LandRequest& request);
    /// Reports what became of the requests. Call it once a frame.
    void take_answers();

private:
    LandLink& link_;
    Outcome on_outcome_;
    std::optional<std::uint32_t> question_;
    /// Still without an answer.
    std::map<std::uint32_t, land::LandRequest> requests_;
};

}  // namespace vw::client
