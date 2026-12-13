#include <VWPairing/Crypto/SystemCrypto.hpp>
#include <VWPairing/Finding/Announcement.hpp>

#include <gtest/gtest.h>

#include <vector>

namespace vw::pairing {
namespace {

const SystemCrypto kCrypto;

TEST(AnnouncementTest, SaysNothingWithoutAReason) {
    EXPECT_FALSE(Announcement::make(kCrypto, {}, false));
    EXPECT_TRUE(Announcement::make(kCrypto, {}, true));
}

TEST(AnnouncementTest, EveryPairedDeviceKnowsItsGlasses) {
    std::vector<Bytes32> hints;
    for (std::size_t i = 0; i < Announcement::kMostPairs; ++i) {
        hints.push_back(kCrypto.random());
        const auto said = Announcement::make(kCrypto, hints, false);
        for (const auto& hint : hints) {
            EXPECT_TRUE(Announcement::is_from(kCrypto, *said, hint));
        }
        EXPECT_FALSE(Announcement::is_from(kCrypto, *said, kCrypto.random()));
    }
}

TEST(AnnouncementTest, LooksTheSameHoweverManyArePaired) {
    const std::array<Bytes32, 1> one{kCrypto.random()};
    const auto first = Announcement::make(kCrypto, one, false);
    const auto second = Announcement::make(kCrypto, one, false);
    EXPECT_EQ(first->size(), Announcement::make(kCrypto, {}, true)->size());
    for (std::size_t from = 1; from < Announcement::kBytes; from += Announcement::kPart) {
        EXPECT_FALSE(std::ranges::equal(View{*first}.subspan(from, Announcement::kPart),
                                        View{*second}.subspan(from, Announcement::kPart)))
            << "nobody can follow them by it";
    }
}

TEST(AnnouncementTest, TellsWhenSomebodyMayPair) {
    EXPECT_TRUE(Announcement::is_page_open(*Announcement::make(kCrypto, {}, true)));
    const std::array<Bytes32, 1> one{kCrypto.random()};
    EXPECT_FALSE(Announcement::is_page_open(*Announcement::make(kCrypto, one, false)));
}

TEST(AnnouncementTest, OtherBytesAreNobodys) {
    const auto hint = kCrypto.random();
    EXPECT_FALSE(Announcement::is_from(kCrypto, {}, hint));
    EXPECT_FALSE(Announcement::is_from(kCrypto, Bytes(Announcement::kBytes), hint));
    EXPECT_FALSE(Announcement::is_page_open(Bytes(Announcement::kBytes + 1, 0x11)));
}

}  // namespace
}  // namespace vw::pairing
