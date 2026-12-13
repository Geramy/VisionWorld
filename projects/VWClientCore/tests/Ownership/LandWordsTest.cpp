#include <VWClientCore/Ownership/LandWords.hpp>

#include <gtest/gtest.h>

#include <cstdint>
#include <set>

namespace vw::client {
namespace {

TEST(LandWordsTest, EveryRefusalHasASentenceOfItsOwn) {
    constexpr auto kCount = static_cast<std::uint8_t>(land::Refusal::BadContent) + 1U;
    std::set<std::string_view> sentences;
    for (std::uint8_t i = 0; i <= kCount; ++i) {
        sentences.insert(in_words(land::Refusal{i}));
    }
    EXPECT_EQ(sentences.size(), kCount + 1U) << "one more for a reason that is not known";
}

}  // namespace
}  // namespace vw::client
