#pragma once

#include <VWClientCore/Ownership/LandLink.hpp>
#include <VWClientCore/Ownership/LandNews.hpp>
#include <VWSchemas/common/Space_generated.h>
#include <VWShared/Land/LandRequest.hpp>

#include <cstdint>
#include <functional>
#include <map>
#include <optional>
#include <string>
#include <utility>

namespace vw::client {

/// Asks about the land that the player points at, and for changes of it. It must be the
/// only one that asks through its link, on one thread.
class LandDesk {
public:
    /// A sentence for the player about what they asked for, in English.
    using Tell = std::function<void(std::string)>;

    /// `link` must outlive this.
    LandDesk(LandLink& link, Tell tell) : link_(link), tell_(std::move(tell)) {}

    /// The answer to an earlier question no longer matters then.
    void ask(const wire::WorldPosition& place) { question_ = link_.ask(place); }
    /// The answer to the last question no longer matters.
    void forget() { question_.reset(); }
    /// The answer to the last question, once.
    [[nodiscard]] std::optional<LandNews> take_news();

    void forget_observation() { observation_.reset(); }
    using Observe = std::function<void(LandNews)>;
    void observe(const wire::WorldPosition& place, Observe reply) {
        if (const auto number = link_.ask(place)) { observation_ = std::pair{*number, std::move(reply)}; }
    }
    [[nodiscard]] const KnownLand::Cities& nearby_cities() { return link_.nearby_cities(); }

    void request(const land::LandRequest& request);
    /// Tells what became of the requests. Call it once a frame.
    void take_answers(float seconds);

private:
    struct Waiting {
        land::LandRequest request;
        float seconds = 0.0F;
    };

    /// The server answers when a change is stored, which can take long, and not at all when
    /// the connection breaks.
    void wait(float seconds);

    LandLink& link_;
    Tell tell_;
    std::optional<std::uint32_t> question_;
    std::optional<std::pair<std::uint32_t, Observe>> observation_;
    /// Still without an answer.
    std::map<std::uint32_t, Waiting> requests_;
};

}  // namespace vw::client
