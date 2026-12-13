#include <VWClientCore/Files/KeptFiles.hpp>

#include <gtest/gtest.h>

#include <chrono>

namespace vw::client {
namespace {

using namespace std::chrono_literals;

FileLink::Content file(int content, std::size_t size = 40'000) {
    return std::make_shared<const ByteBuffer>(size, static_cast<std::byte>(content));
}

FileLink::Fetching wish_for(const FileLink::Content& content) {
    return {Sha256::of(*content), static_cast<std::uint32_t>(content->size())};
}

class KeptFilesTest : public testing::Test {
protected:
    KeptFilesTest() { std::filesystem::remove_all(folder_); }
    ~KeptFilesTest() override { std::filesystem::remove_all(folder_); }

    KeptFiles open(std::uint64_t room = 100'000) { return {link_, folder_, 0, room}; }

    void bring(const FileLink::Content& content) { link_->settle({Sha256::of(*content), content}); }

    std::filesystem::path folder_ =
        std::filesystem::path{testing::TempDir()} /
        testing::UnitTest::GetInstance()->current_test_info()->name();
    std::shared_ptr<FileLink> link_ = std::make_shared<FileLink>();
    TimePoint now_{1h};
};

TEST_F(KeptFilesTest, FetchesOnceAndThenHasIt) {
    const auto wood = file(1);
    {
        auto files = open();
        EXPECT_FALSE(files.find(wish_for(wood), now_));
        ASSERT_TRUE(link_->next_to_fetch());
        bring(wood);
        files.tend(now_);
        const auto found = files.find(wish_for(wood), now_);
        ASSERT_TRUE(found);
        EXPECT_EQ(*found, *wood);
    }
    auto later = open();
    EXPECT_TRUE(later.find(wish_for(wood), now_));
    EXPECT_FALSE(link_->next_to_fetch());
}

TEST_F(KeptFilesTest, AsksAgainLaterForWhatTheWorldDidNotHave) {
    const auto wood = file(1);
    auto files = open();
    EXPECT_FALSE(files.find(wish_for(wood), now_));
    link_->settle({Sha256::of(*wood), nullptr});
    files.tend(now_);
    EXPECT_FALSE(files.find(wish_for(wood), now_ + 1s));
    EXPECT_FALSE(link_->next_to_fetch());
    EXPECT_FALSE(files.find(wish_for(wood), now_ + 1min));
    EXPECT_TRUE(link_->next_to_fetch());
}

TEST_F(KeptFilesTest, AsksAgainSoonWhileTheWorldLooksForIt) {
    const auto wood = file(1);
    auto files = open();
    EXPECT_FALSE(files.find(wish_for(wood), now_));
    link_->settle({Sha256::of(*wood), nullptr, true});
    files.tend(now_);
    EXPECT_FALSE(files.find(wish_for(wood), now_ + 1s));
    EXPECT_TRUE(link_->next_to_fetch());
}

TEST_F(KeptFilesTest, GivesTheWorldWhatItLost) {
    const auto wood = file(1);
    auto files = open();
    bring(wood);
    link_->ask(Sha256::of(*wood));
    link_->ask(Sha256::of(*file(2)));
    files.tend(now_);
    const auto help = link_->next_to_send();
    ASSERT_TRUE(help);
    EXPECT_EQ(*help->content, *wood);
    link_->note(help->hash, {.sent = 0, .end = files::FileState::Kept});
    EXPECT_FALSE(link_->next_to_send()) << "it does not have the other";
    link_->set_helps(false);
    link_->ask(Sha256::of(*wood));
    files.tend(now_);
    EXPECT_FALSE(link_->next_to_send());
}

TEST_F(KeptFilesTest, GivesWhatTheDiskHasNoRoomFor) {
    const auto wood = file(1);
    auto files = open(1000);
    bring(wood);
    files.tend(now_);
    EXPECT_TRUE(files.find(wish_for(wood), now_));
    EXPECT_FALSE(files.find(wish_for(wood), now_)) << "only once";
}

TEST_F(KeptFilesTest, FetchesAgainWhatTheSystemTookAway) {
    const auto wood = file(1);
    auto files = open();
    bring(wood);
    files.tend(now_);
    std::filesystem::remove_all(folder_);
    EXPECT_FALSE(files.find(wish_for(wood), now_));
    ASSERT_TRUE(link_->next_to_fetch());
    bring(wood);
    files.tend(now_);
    EXPECT_TRUE(files.find(wish_for(wood), now_));
}

}  // namespace
}  // namespace vw::client
