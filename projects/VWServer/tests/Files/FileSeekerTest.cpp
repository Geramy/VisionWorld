#include <VWServer/Files/FileSeeker.hpp>

#include <VWShared/Net/LoopbackNetwork.hpp>

#include <gtest/gtest.h>

#include <vector>

namespace vw::server {
namespace {

using namespace std::chrono_literals;

const files::FileHash kWood{1};
constexpr std::uint64_t kPeople = 40;

class FileSeekerTest : public testing::Test {
protected:
    FileSeekerTest() {
        for (std::uint64_t i = 2; i < kPeople + 2; ++i) {
            inside_[PeerId{i}] = 0;
            lines_.push_back(network_.attach(PeerId{i}));
        }
    }

    /// Who is asked in a step at this time.
    std::vector<PeerId> asked_at(std::chrono::milliseconds time) {
        seeker_.step(server_, inside_, TimePoint{time});
        std::vector<PeerId> asked;
        for (std::size_t i = 0; i < lines_.size(); ++i) {
            lines_[i].poll([&](PeerId, packets::Channel, ByteView) { asked.push_back(PeerId{i + 2}); });
        }
        return asked;
    }

    FileSeeker seeker_;
    net::LoopbackNetwork network_;
    net::LoopbackTransport server_ = network_.attach(PeerId{1});
    std::vector<net::LoopbackTransport> lines_;
    std::map<PeerId, int> inside_;
};

TEST_F(FileSeekerTest, AsksThoseWhoHaveItFirst) {
    seeker_.has(kWood, PeerId{30});
    seeker_.seek(kWood, files::FileKind::Page, TimePoint{0ms});
    EXPECT_EQ(asked_at(0ms), std::vector{PeerId{30}});
    EXPECT_TRUE(asked_at(400ms).empty());
    EXPECT_EQ(asked_at(500ms).size(), 8U);
    EXPECT_EQ(asked_at(1'000ms).size(), 16U);
}

TEST_F(FileSeekerTest, AsksEveryoneOnceAndThenGivesUpForAWhile) {
    seeker_.seek(kWood, files::FileKind::Model, TimePoint{0ms});
    std::size_t asked = 0;
    for (auto time = 0ms; time <= 8s; time += 500ms) {
        asked += asked_at(time).size();
    }
    EXPECT_EQ(asked, kPeople);
    EXPECT_FALSE(seeker_.sought(kWood));
    seeker_.seek(kWood, files::FileKind::Model, TimePoint{9s});
    EXPECT_FALSE(seeker_.sought(kWood));
    EXPECT_TRUE(asked_at(60s).empty());
    seeker_.seek(kWood, files::FileKind::Model, TimePoint{60s});
    EXPECT_EQ(asked_at(60s).size(), 8U);
}

TEST_F(FileSeekerTest, AsksNobodyElseWhileItComes) {
    seeker_.seek(kWood, files::FileKind::Page, TimePoint{0ms});
    EXPECT_EQ(asked_at(0ms).size(), 8U);
    for (auto time = 100ms; time <= 20s; time += 1s) {
        seeker_.is_coming(kWood, TimePoint{time});
        EXPECT_TRUE(asked_at(time).empty());
    }
    EXPECT_EQ(asked_at(30s).size(), 16U) << "whoever brought it has left";
    seeker_.found(kWood);
    EXPECT_TRUE(asked_at(60s).empty());
}

}  // namespace
}  // namespace vw::server
