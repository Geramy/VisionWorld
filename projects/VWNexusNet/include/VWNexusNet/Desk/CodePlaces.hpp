#pragma once

#include <chrono>
#include <cstddef>
#include <cstdint>
#include <deque>
#include <string>
#include <utility>

namespace vw::nexus {

/// Who may have a code now. Nexus keeps only so many unused codes of one owner, and
/// nobody can tell from here which have been used. So each code takes up a place until
/// Nexus has forgotten it for certain, and nobody may take more than a few.
class CodePlaces {
public:
    using TimePoint = std::chrono::steady_clock::time_point;

    enum class Verdict : std::uint8_t {
        Yes,
        /// All places are taken. One becomes free soon.
        Later,
        /// This one has had its share for now.
        No
    };

    struct Limits {
        /// Nexus holds 64, see kLinkTokenMaxPerOwner there, and the keeper of the
        /// group leaves some of them for world servers.
        std::size_t places = 60;
        std::size_t places_of_each = 3;
        /// While more than this many are taken, whoever has had one gets no second.
        std::size_t crowded = 32;
        /// Nexus lets no code end before 60 s, and counts in whole seconds.
        std::chrono::seconds time{62};
    };

    explicit CodePlaces(const Limits& limits) : limits_(limits) {}

    /// `from` is a Neighbourhood. Yes takes a place.
    [[nodiscard]] Verdict ask(const std::string& from, TimePoint now);
    /// The last one to get a place did not get a code after all.
    void give_back() { taken_.pop_back(); }

private:
    Limits limits_;
    std::deque<std::pair<TimePoint, std::string>> taken_;
};

}  // namespace vw::nexus
