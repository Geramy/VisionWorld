#include "../Support/TestDatabase.hpp"

#include <VWStorage/Mail/PostgresMailStore.hpp>

namespace vw::storage {
namespace {

using namespace land;
using Keeping = PostgresMailStore::Keeping;

constexpr PersonId kAnn{0xFFFF'0000'0000'0001};
constexpr PersonId kBob{2};
constexpr PersonId kCat{3};

class PostgresMailStoreTest : public TestDatabase {
protected:
    void SetUp() override {
        TestDatabase::SetUp();
        if (!IsSkipped()) {
            make_tables();
            for (const auto person : {kAnn, kBob, kCat}) {
                Connection{address()}.run("INSERT INTO people (person, is_suspended) VALUES ($1, false)",
                                          Parameters{person});
            }
            store_.emplace(address());
        }
    }

    static Letter letter(std::uint64_t id, const chat::Audience& audience,
                         std::vector<PersonId> readers, std::int64_t at = 100) {
        return {.message = {.id = MessageId{id}, .audience = audience, .from = kAnn,
                            .name = "Ann \"'; --", .sent_at_ms = at, .text = "'); \xE2\x9D\xA4\n"},
                .readers = std::move(readers)};
    }

    std::optional<PostgresMailStore> store_;
};

TEST_F(PostgresMailStoreTest, ARestartKeepsWhatNobodyHasRead) {
    const auto first = letter(~std::uint64_t{0}, GroupId{4}, {kBob, kCat}, 100);
    EXPECT_EQ(store_->keep(first), Keeping::Kept);
    EXPECT_EQ(store_->keep(first), Keeping::Kept) << "after an answer got lost";
    const auto second = letter(2, kAnn, {kBob}, 200);
    EXPECT_EQ(store_->keep(second), Keeping::Kept);
    store_.emplace(address());
    const std::vector<Mail> both{{first.message, false}, {second.message, false}};
    EXPECT_EQ(store_->waiting_for(kBob), both);
    EXPECT_TRUE(store_->forget(kBob, first.message.id));
    EXPECT_EQ(store_->waiting_for(kBob)->size(), 1U);
    EXPECT_EQ(store_->waiting_for(kCat)->size(), 1U);
}

TEST_F(PostgresMailStoreTest, TellsTheWriterWhatAFriendNeverRead) {
    EXPECT_EQ(store_->keep(letter(1, kAnn, {kBob}, 100)), Keeping::Kept);
    EXPECT_EQ(store_->keep(letter(2, GroupId{4}, {kBob}, 100)), Keeping::Kept);
    EXPECT_EQ(store_->keep(letter(3, kAnn, {kBob}, 200)), Keeping::Kept);
    EXPECT_TRUE(store_->expire(150, 1'000));
    EXPECT_EQ(store_->waiting_for(kBob)->size(), 1U);
    const std::vector<Mail> notice{{{.id = MessageId{1}, .audience = kBob, .from = kAnn,
                                     .name = {}, .sent_at_ms = 100, .text = {}},
                                    true}};
    EXPECT_EQ(store_->waiting_for(kAnn), notice);
    EXPECT_TRUE(store_->forget(kBob, MessageId{3}));
    EXPECT_TRUE(store_->expire(1'001, 2'000));
    EXPECT_TRUE(store_->waiting_for(kAnn)->empty());
}

TEST_F(PostgresMailStoreTest, NobodysBoxGrowsWithoutEnd) {
    for (std::uint64_t id = 1; id <= PostgresMailStore::kMostWaiting; ++id) {
        ASSERT_EQ(store_->keep(letter(id, kAnn, {kBob})), Keeping::Kept);
    }
    EXPECT_EQ(store_->keep(letter(9'999, kAnn, {kBob})), Keeping::Full);
    EXPECT_EQ(store_->keep(letter(9'998, GroupId{4}, {kBob, kCat})), Keeping::Kept);
    EXPECT_EQ(store_->waiting_for(kBob)->size(), PostgresMailStore::kMostWaiting);
    EXPECT_EQ(store_->waiting_for(kCat)->size(), 1U);
}

TEST_F(PostgresMailStoreTest, ForgetsAllOfSomeoneWhoIsNoMore) {
    const auto report = [](std::uint64_t id, PersonId by, PersonId about) {
        return FiledReport{.id = MessageId{id}, .reporter = by, .made_at_ms = 1'000'000,
                           .name = "Name", .report = {about, chat::ReportReason::Name, {}}};
    };
    EXPECT_TRUE(store_->file(report(1, kAnn, kBob)));
    EXPECT_TRUE(store_->file(report(2, kBob, kAnn)));
    EXPECT_EQ(store_->keep(letter(1, kAnn, {kBob})), Keeping::Kept);
    auto from_bob = letter(2, kBob, {kAnn, kCat});
    from_bob.message.from = kBob;
    EXPECT_EQ(store_->keep(from_bob), Keeping::Kept);

    EXPECT_TRUE(store_->forget_all_of(kAnn));
    EXPECT_TRUE(store_->waiting_for(kBob)->empty());
    EXPECT_TRUE(store_->waiting_for(kAnn)->empty());
    EXPECT_EQ(store_->waiting_for(kCat)->size(), 1U);
    EXPECT_EQ(count("SELECT count(*) FROM reports"), 1);
    EXPECT_EQ(count("SELECT count(*) FROM reports WHERE reported < 0"), 1) << "about Ann";
}

TEST_F(PostgresMailStoreTest, TheRestGoesLaterWhenTheServerStoppedInBetween) {
    EXPECT_EQ(store_->keep(letter(1, kAnn, {kBob})), Keeping::Kept);
    Connection{address()}.run("DELETE FROM people WHERE person = $1", Parameters{kAnn});
    EXPECT_TRUE(store_->expire(50, 100));
    EXPECT_TRUE(store_->waiting_for(kBob)->empty());
}

TEST_F(PostgresMailStoreTest, NoProblemRepeatsAMessage) {
    std::string told;
    PostgresMailStore store{address(), [&](const std::string& problem) { told += problem; }};
    Connection{address()}.run("ALTER TABLE mail ADD CHECK (length(body) < 5)");
    auto secret = letter(1, kAnn, {kBob});
    secret.message.text = "a secret";
    EXPECT_EQ(store.keep(secret), Keeping::Unreachable);
    EXPECT_FALSE(told.empty());
    EXPECT_EQ(told.find("secret"), std::string::npos);
}

TEST_F(PostgresMailStoreTest, TheTableStaysOutOfTheJournal) {
    EXPECT_EQ(count("SELECT count(*) FROM pg_class WHERE relname = 'mail' "
                    "AND relpersistence = 'u'"), 1);
}

}  // namespace
}  // namespace vw::storage
