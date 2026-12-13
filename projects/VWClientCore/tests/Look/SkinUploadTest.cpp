#include <VWClientCore/Look/SkinUpload.hpp>

#include <gtest/gtest.h>

namespace vw::client {
namespace {

using files::FileKind;
using files::FileState;
using State = SkinUpload::State;
using namespace std::chrono_literals;

FileLink::Sending file(int content, FileKind kind) {
    const auto bytes = std::make_shared<const ByteBuffer>(100, static_cast<std::byte>(content));
    return {Sha256::of(*bytes), kind, bytes};
}

class SkinUploadTest : public testing::Test {
protected:
    void end(FileState state) {
        const auto next = link_->next_to_send();
        ASSERT_TRUE(next);
        link_->note(next->hash, {.sent = 100, .end = state});
    }

    const FileLink::Sending page_ = file(1, FileKind::Page);
    const FileLink::Sending skin_ = file(2, FileKind::Skin);
    std::shared_ptr<FileLink> link_ = std::make_shared<FileLink>();
    int readings_ = 0;
    SkinUpload upload_{link_, [this](const Sha256::Digest& wanted) {
                           ++readings_;
                           return wanted == skin_.hash ? std::vector{page_, skin_}
                                                       : std::vector<FileLink::Sending>{};
                       }};
    TimePoint now_{1h};
};

TEST_F(SkinUploadTest, BringsThePicturesAndThenTheSkin) {
    EXPECT_EQ(upload_.bring(skin_.hash, now_), State::Underway);
    EXPECT_EQ(link_->next_to_send()->hash, page_.hash);
    end(FileState::Kept);
    EXPECT_EQ(upload_.bring(skin_.hash, now_), State::Underway);
    EXPECT_EQ(link_->next_to_send()->hash, skin_.hash);
    end(FileState::Kept);
    EXPECT_EQ(upload_.bring(skin_.hash, now_), State::Done);
    EXPECT_EQ(upload_.bring(skin_.hash, now_), State::Done);
    EXPECT_EQ(readings_, 1);
}

TEST_F(SkinUploadTest, TriesAgainWhenTheWorldHadNoRoom) {
    EXPECT_EQ(upload_.bring(skin_.hash, now_), State::Underway);
    end(FileState::Full);
    EXPECT_EQ(upload_.bring(skin_.hash, now_), State::Underway);
    EXPECT_EQ(upload_.bring(skin_.hash, now_ + 59s), State::Underway);
    EXPECT_FALSE(link_->next_to_send());
    EXPECT_EQ(upload_.bring(skin_.hash, now_ + 60s), State::Underway);
    EXPECT_EQ(link_->next_to_send()->hash, page_.hash);
}

TEST_F(SkinUploadTest, SaysWhenTheWorldNeverTakesIt) {
    EXPECT_EQ(upload_.bring(skin_.hash, now_), State::Underway);
    end(FileState::TakenAway);
    EXPECT_EQ(upload_.bring(skin_.hash, now_), State::Refused);
    EXPECT_EQ(upload_.bring(skin_.hash, now_ + 1h), State::Refused);
    EXPECT_FALSE(link_->next_to_send());
}

TEST_F(SkinUploadTest, ASkinThatIsNotHereCannotBeBrought) {
    EXPECT_EQ(upload_.bring(page_.hash, now_), State::Refused);
    EXPECT_EQ(upload_.bring(skin_.hash, now_), State::Underway) << "another one can";
}

}  // namespace
}  // namespace vw::client
