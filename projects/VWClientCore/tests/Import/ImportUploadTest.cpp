#include <VWClientCore/Import/ImportUpload.hpp>

#include <gtest/gtest.h>

#include <memory>

namespace vw::client {
namespace {

using files::FileKind;
using files::FileState;
using namespace std::chrono_literals;

FileLink::Sending file(int content, FileKind kind) {
    const auto bytes = std::make_shared<const ByteBuffer>(1000, static_cast<std::byte>(content));
    return {Sha256::of(*bytes), kind, bytes};
}

class ImportUploadTest : public testing::Test {
protected:
    /// Says how the file ended that the network thread would send now.
    void end(FileState state) {
        const auto next = link_->next_to_send();
        ASSERT_TRUE(next);
        link_->note(next->hash, {.sent = 1000, .end = state});
        upload_->tend(now_);
    }

    FileLink::Sending page_ = file(1, FileKind::Page);
    FileLink::Sending model_ = file(2, FileKind::Model);
    std::shared_ptr<FileLink> link_ = std::make_shared<FileLink>();
    std::unique_ptr<ImportUpload> upload_ =
        std::make_unique<ImportUpload>(link_, std::vector{page_, model_});
    TimePoint now_{1h};
};

TEST_F(ImportUploadTest, SendsTheModelLast) {
    EXPECT_EQ(link_->next_to_send()->hash, page_.hash);
    link_->note(page_.hash, {.sent = 500, .end = {}});
    EXPECT_FLOAT_EQ(upload_->share(), 0.25F);
    end(FileState::Kept);
    EXPECT_EQ(link_->next_to_send()->hash, model_.hash);
    EXPECT_FALSE(upload_->is_done());
    end(FileState::Kept);
    EXPECT_TRUE(upload_->is_done());
    EXPECT_FLOAT_EQ(upload_->share(), 1.0F);
    EXPECT_FALSE(link_->next_to_send());
}

TEST_F(ImportUploadTest, BeginsAnewWhenTheWorldWasBusy) {
    end(FileState::Kept);
    end(FileState::Busy);
    upload_->tend(now_ + 1s);
    EXPECT_FALSE(link_->next_to_send());
    now_ += 10s;
    upload_->tend(now_);
    ASSERT_TRUE(link_->next_to_send());
    EXPECT_EQ(link_->next_to_send()->hash, page_.hash);
    EXPECT_FALSE(upload_->end());
}

TEST_F(ImportUploadTest, GivesUpWhenTheWorldStaysBusy) {
    for (int i = 0; i < 5; ++i) {
        end(FileState::Busy);
        now_ += 10s;
        upload_->tend(now_);
    }
    EXPECT_EQ(upload_->end(), FileState::Busy);
    EXPECT_FALSE(link_->next_to_send());
}

TEST_F(ImportUploadTest, SaysWhyItWasNotTaken) {
    end(FileState::TooMuch);
    ASSERT_EQ(upload_->end(), FileState::TooMuch);
    EXPECT_FALSE(upload_->is_done());
    EXPECT_NE(ImportUpload::words_for(*upload_->end()), ImportUpload::words_for(FileState::Wrong));
}

TEST_F(ImportUploadTest, NothingLeavesAfterACancel) {
    upload_.reset();
    EXPECT_FALSE(link_->next_to_send());
}

}  // namespace
}  // namespace vw::client
