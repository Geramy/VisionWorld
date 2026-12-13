#include "../Support/InventoryWorld.hpp"
#include "../Support/LandWorld.hpp"

#include <VWLand/Office/ThingCommands.hpp>
#include <VWStorage/Mail/PostgresMailStore.hpp>

#include <set>
#include <string>

namespace vw::storage {
namespace {

using namespace land;
using inventory::kTop;
using Rules = inventory::InventoryRules;

/// A number, a word and a key that nothing else in the database looks like.
constexpr PersonId kGone{0x0123'4567'89AB'CDEF};
constexpr const char* kWord = "Sesame";
constexpr std::uint8_t kKeyByte = 0xAB;

class RemovedPersonTest : public TestDatabase {
protected:
    void SetUp() override {
        TestDatabase::SetUp();
        if (!IsSkipped()) {
            make_tables();
        }
    }

    /// The tables with a row in which something is left of them.
    [[nodiscard]] std::set<std::string> tables_with_them() const {
        Connection connection{address()};
        const auto tables = connection.run(
            "SELECT tablename::text FROM pg_tables WHERE schemaname = 'public'");
        std::set<std::string> found;
        for (int i = 0; i < tables.size(); ++i) {
            const auto table = tables.text(i, 0);
            // Bytes are shown as hexadecimal digits.
            const auto sql = "SELECT count(*) FROM \"" + table +
                             "\" AS t WHERE t::text LIKE '%81985529216486895%' "
                             "OR t::text LIKE '%Sesame%' OR t::text LIKE '%536573616d65%' "
                             "OR t::text LIKE '%abababababababab%'";
            if (connection.run(sql.c_str()).integer(0, 0) > 0) {
                found.insert(table);
            }
        }
        return found;
    }
};

void fill_land(LandWorld& world) {
    world.enrol_everyone();
    DeviceKey device{};
    device.fill(kKeyByte);
    const PersonKey key{device};
    ASSERT_TRUE(world.operate(&OperatorCommands::enrol, kGone));
    ASSERT_TRUE(world.operate(&OperatorCommands::replace_key, kGone, key));
    ASSERT_TRUE(world.operate(&OperatorCommands::admit, Arrival{key, device, kWord}));
    ASSERT_TRUE(world.ask(kGone, &PeopleCommands::befriend, kBob));
    ASSERT_TRUE(world.ask(kBob, &PeopleCommands::befriend, kGone));
    ASSERT_TRUE(world.ask(kCat, &PeopleCommands::block, kGone, kWord));
    ASSERT_TRUE(world.ask(kGone, &PeopleCommands::found_group, kWord));
    ASSERT_NE(world.claim(kGone, {}), AreaId{});

    const auto bobs = world.claim(kBob, kCities.at(1, 0));
    ASSERT_TRUE(world.ask(kBob, &AreaCommands::give, bobs, kGone, Grant{{Action::Build}, {}}));
    ASSERT_TRUE(world.ask(kBob, &AreaCommands::offer, bobs, Offer{.credits = 9, .buyer = kGone}));
    const auto build = [&] {
        return world.ask(kGone, &ThingCommands::place, kCities.at(1, 0), things::ThingForm{},
                         things::ThingPose{.place = things::ThingPlace::at({10, 2, 3})}, 3.0F);
    };
    ASSERT_TRUE(build());
    const auto sent_home = build();
    ASSERT_TRUE(sent_home);
    ASSERT_TRUE(world.ask(kBob, &ThingCommands::remove, sent_home->things.put.front().key()));
    const auto cats = world.claim(kCat, kCities.at(2, 0));
    ASSERT_TRUE(world.ask(kCat, &AreaCommands::ban, cats, kGone, Term{}));
}

void fill_mail(PostgresMailStore& mail) {
    const auto letter = [](std::uint64_t id, PersonId from, PersonId to) {
        return Letter{.message = {.id = MessageId{id}, .audience = to, .from = from, .name = kWord,
                                  .sent_at_ms = 100, .text = kWord},
                      .readers = {to}};
    };
    ASSERT_EQ(mail.keep(letter(1, kGone, kBob)), PostgresMailStore::Keeping::Kept);
    ASSERT_EQ(mail.keep(letter(2, kBob, kGone)), PostgresMailStore::Keeping::Kept);
    ASSERT_TRUE(mail.file(FiledReport{.id = MessageId{3}, .reporter = kGone, .made_at_ms = 100,
                                      .name = "Bob",
                                      .report = {kBob, chat::ReportReason::Name, {}}}));
}

TEST_F(RemovedPersonTest, NoTableKnowsThemButTheLog) {
    LandWorld world{address(), 1};
    fill_land(world);
    PostgresMailStore mail{address()};
    fill_mail(mail);
    InventoryWorld theirs{address(), kGone};
    InventoryWorld bob{address(), kBob};
    ASSERT_EQ(theirs.run(&Rules::make_folder, kTop, kWord), Saving::Saved);
    const auto secret = theirs.note(kWord, kWord);
    const auto poem = theirs.note("Poem", "Roses");
    ASSERT_EQ(theirs.run(&Rules::give, Rules::Ids{poem}, kBob), Saving::Saved);
    ASSERT_EQ(bob.run(&Rules::take, bob.loaded().gifts.front()), Saving::Saved);
    ASSERT_EQ(theirs.run(&Rules::give, Rules::Ids{secret}, kCat), Saving::Saved);
    const auto list = bob.note("List", "Milk");
    ASSERT_EQ(bob.run(&Rules::give, Rules::Ids{list}, kGone), Saving::Saved);
    ASSERT_EQ(bob.run(&Rules::give, Rules::Ids{*bob.tree().children_of(kTop).begin()}, kCat),
              Saving::Saved);
    for (const auto* table : {"people", "grants", "bans", "areas", "contents", "gifts", "mail",
                              "reports", "inventory_entries", "gift_entries", "things",
                              "things_at_home"}) {
        EXPECT_TRUE(tables_with_them().contains(table)) << table << " is not looked through";
    }

    ASSERT_TRUE(world.operate(&OperatorCommands::remove, kGone)) << world.problem();
    EXPECT_TRUE(mail.forget_all_of(kGone));
    EXPECT_TRUE(bob.store().clear_after(kGone)) << bob.problem();
    EXPECT_EQ(tables_with_them(), std::set<std::string>{"land_log"});

    // What Bob took is his. Neither does it bring the number back when he changes or copies it.
    EXPECT_EQ(bob.loaded().entries.size(), 2U);
    EXPECT_EQ(bob.store().read(inventory::ContentHash::of(bob.bytes_of("Roses"))),
              bob.bytes_of("Roses"));
    for (const auto& entry : bob.loaded().entries) {
        EXPECT_EQ(bob.run(&Rules::copy, Rules::Ids{entry.id}, kTop), Saving::Saved);
    }
    EXPECT_EQ(bob.loaded().entries.size(), 4U);
    EXPECT_EQ(tables_with_them(), std::set<std::string>{"land_log"});
}

}  // namespace
}  // namespace vw::storage
