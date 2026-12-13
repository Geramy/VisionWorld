#include <VWClientCore/Import/PreviewAdvice.hpp>

#include <VWClientCore/Import/UnitGuess.hpp>

#include <format>

namespace vw::client {

namespace {

bool is_usual(float metres) {
    return metres >= PreviewAdvice::kShortestMetres && metres <= PreviewAdvice::kLongestMetres;
}

}  // namespace

float PreviewAdvice::first_scale(const PreviewFacts& facts) {
    return is_usual(facts.longest_side()) ? 1.0F : UnitGuess::of(facts.longest_side()).metres;
}

std::vector<PreviewAdvice> PreviewAdvice::on(const PreviewFacts& facts, float scale) {
    std::vector<PreviewAdvice> all;
    const auto longest = facts.longest_side() * scale;
    if (!is_usual(facts.longest_side()) && scale != 1.0F && is_usual(longest)) {
        all.push_back({.words = std::format("In metres it would be {:.3g} m long, so another unit was chosen. "
                                            "Is the size right?",
                                            facts.longest_side())});
    } else if (!is_usual(longest)) {
        const auto& unit = UnitGuess::of(facts.longest_side());
        PreviewAdvice advice{.words = longest > kLongestMetres ? "It is larger than 100 m."
                                                               : "It is smaller than 1 cm."};
        if (unit.metres != scale) {
            advice.cure = std::format("It is in {}", unit.name);
            advice.scale = unit.metres;
        }
        all.push_back(std::move(advice));
    }
    if (facts.triangles > kMostTriangles) {
        all.push_back({.words = "It has very many triangles, so it may look less smooth to others."});
    }
    if (facts.missing_pictures > 0) {
        all.push_back({.words = facts.missing_pictures == 1 ? "One of its pictures is missing."
                                                            : "Some of its pictures are missing."});
    }
    if (facts.has_skeleton) {
        all.push_back({.words = "It will not move by itself. Bones and movements are left out."});
    }
    return all;
}

}  // namespace vw::client
