#include <VWBot/Land/LandReport.hpp>

namespace vw::bot {

std::optional<std::string> LandReport::problem() const {
    if (steps_without_ground > 0) {
        return "had no ground under it " + std::to_string(steps_without_ground) + " times";
    }
    if (gaps > 0) {
        return "got land with " + std::to_string(gaps) + " gaps";
    }
    if (repeats > 0) {
        return "got " + std::to_string(repeats) + " pieces of land twice";
    }
    if (differences > 0) {
        return "got other land than the first bot in " + std::to_string(differences) + " places";
    }
    return is_surrounded ? std::nullopt : std::optional<std::string>{"lacks land close by"};
}

}  // namespace vw::bot
