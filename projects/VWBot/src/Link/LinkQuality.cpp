#include <VWBot/Link/LinkQuality.hpp>

#include <stdexcept>
#include <string>

namespace vw::bot {

LinkQuality LinkQuality::named(std::string_view name) {
    using std::chrono::milliseconds;
    if (name == "good") {
        return {.delay = milliseconds{20}, .jitter = milliseconds{5}};
    }
    if (name == "fair") {
        return {.delay = milliseconds{80}, .jitter = milliseconds{20}, .loss = 0.01};
    }
    if (name == "far") {
        return {.delay = milliseconds{200}, .jitter = milliseconds{40}, .loss = 0.01};
    }
    if (name == "lossy") {
        return {.delay = milliseconds{80}, .jitter = milliseconds{60}, .loss = 0.05};
    }
    if (name == "bursty") {
        return {.delay = milliseconds{80}, .jitter = milliseconds{20}, .loss = 0.05, .lost_in_a_row = 5.0};
    }
    if (name == "breaking") {
        return {.delay = milliseconds{20},
                .jitter = milliseconds{5},
                .break_after = milliseconds{8'000},
                .break_length = milliseconds{2'000}};
    }
    throw std::invalid_argument("there is no link called " + std::string{name});
}

}  // namespace vw::bot
