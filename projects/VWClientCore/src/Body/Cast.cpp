#include <VWClientCore/Body/Cast.hpp>

#include <VWClientCore/Body/BodyMath.hpp>

#include <algorithm>
#include <numeric>

namespace vw::client {

void Cast::add(std::string_view name) {
    // FNV-1a, which is the same on every device.
    std::uint64_t number = 0xCBF2'9CE4'8422'2325ULL;
    for (const char letter : name) {
        number = (number ^ static_cast<unsigned char>(letter)) * 0x100'0000'01B3ULL;
    }
    names_.push_back(number);
    dealt_.clear();
}

std::size_t Cast::pick(PlayerId player) {
    const auto [number, seat] = PlayerRound::of(player);
    auto round = dealt_.find(number);
    if (round == dealt_.end()) {
        round = dealt_.emplace(number, deal(number)).first;
    }
    return round->second[seat];
}

Cast::Round Cast::deal(std::uint64_t number) const {
    Round round{};
    std::vector<std::size_t> left;
    for (std::size_t seat = 0; seat < round.size(); ++seat) {
        if (left.empty()) {
            left.resize(names_.size());
            std::iota(left.begin(), left.end(), std::size_t{0});
        }
        // Each who is left draws a number for this seat, and the highest wins.
        const auto key = body::trait_bits(number * round.size() + seat, 0);
        const auto drawn = [&](std::size_t person) {
            return body::trait_bits(names_[person] ^ key, 0);
        };
        const auto winner = std::ranges::max_element(left, {}, drawn);
        round[seat] = *winner;
        left.erase(winner);
    }
    return round;
}

}  // namespace vw::client
