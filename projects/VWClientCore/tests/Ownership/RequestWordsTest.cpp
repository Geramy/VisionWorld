#include <VWClientCore/Ownership/RequestWords.hpp>

#include <VWClientCore/Ownership/LandWords.hpp>

#include <gtest/gtest.h>

namespace vw::client {
namespace {

TEST(RequestWordsTest, SaysWhatIsDoneOrWhyNot) {
    const land::LandRequest claim = land::ClaimCity{.place = {2, 5}, .name = "Harbour"};
    EXPECT_EQ(what_became_of(claim, std::nullopt), "Harbour is yours now.");
    EXPECT_EQ(what_became_of(claim, land::Refusal::Taken), in_words(land::Refusal::Taken));
    EXPECT_NE(what_became_of(land::SetRoad{.area = AreaId{1}, .is_road = true}, std::nullopt),
              what_became_of(land::SetRoad{.area = AreaId{1}, .is_road = false}, std::nullopt));
}

}  // namespace
}  // namespace vw::client
