#include <VWBot/Chat/SmallTalk.hpp>

#include <array>

namespace vw::bot {
namespace {

constexpr std::array<std::string_view, 6> kPhrases{
    "Hello! Nice to see you.",
    "I am only a bot, but I can read you.",
    "Have you been to the sea yet?",
    "The clouds look good today.",
    "Walk a little with me!",
    "Good to hear from you.",
};

}  // namespace

std::string_view SmallTalk::phrase(std::size_t number) {
    return kPhrases.at(number % kPhrases.size());
}

bool SmallTalk::is_phrase(std::string_view text) {
    return std::ranges::find(kPhrases, text) != kPhrases.end();
}

}  // namespace vw::bot
