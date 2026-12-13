#include <VWClientCore/Ownership/RequestWords.hpp>

#include "../World/Cities.hpp"

#include <VWClientCore/Ownership/LandWords.hpp>

#include <gtest/gtest.h>

namespace vw::client {
namespace {

TEST(RequestWordsTest, SaysWhatIsDoneOrWhyNot) {
    const land::LandRequest claim = land::ClaimCity{.place = kCities.at(2, 5), .name = "Harbour"};
    EXPECT_EQ(what_became_of(claim, std::nullopt), "Harbour is yours now.");
    EXPECT_EQ(what_became_of(claim, land::Refusal::Taken), in_words(land::Refusal::Taken));
    const land::LandRequest rename = land::RenameCity{.area = AreaId{1}, .name = "Bay"};
    EXPECT_EQ(what_became_of(rename, std::nullopt), "The city is called Bay now.");
    const land::LandRequest let_go = land::LetGo{AreaId{1}};
    EXPECT_EQ(what_became_of(let_go, std::nullopt), "This land is no longer yours.");
    EXPECT_EQ(what_became_of(let_go, land::Refusal::AskedOnce), in_words(land::Refusal::AskedOnce));
    EXPECT_NE(what_became_of(land::SetRoad{.area = AreaId{1}, .is_road = true}, std::nullopt),
              what_became_of(land::SetRoad{.area = AreaId{1}, .is_road = false}, std::nullopt));
}

}  // namespace
}  // namespace vw::client
