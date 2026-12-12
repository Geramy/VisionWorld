#pragma once

#include <cstddef>
#include <cstdint>
#include <optional>
#include <string>
#include <vector>

namespace vw::client {

/// Adds up how evenly the server's pictures of the others arrived, and says it in one line.
class ArrivalTally {
public:
    /// A picture of `tick` that arrived at `seconds`. Older ones than the last do not count.
    void add(std::uint32_t tick, std::uint16_t tick_rate_hz, double seconds);

    [[nodiscard]] std::size_t count() const { return gaps_.size(); }
    /// Seconds from the first picture to the last.
    [[nodiscard]] double lasted() const;
    [[nodiscard]] std::string summary() const;

private:
    struct Arrival {
        std::uint32_t tick;
        double seconds;
    };

    std::optional<Arrival> last_;
    std::vector<double> gaps_;
    /// Seconds that each picture came later than an even stream would have it.
    std::vector<double> lateness_;
    std::size_t missing_ = 0;
};

}  // namespace vw::client
