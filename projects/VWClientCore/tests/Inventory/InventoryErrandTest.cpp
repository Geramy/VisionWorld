#include "../World/Cities.hpp"

#include <VWClientCore/Inventory/InventoryErrand.hpp>
#include <VWClientCore/World/WorldVisit.hpp>
#include <VWShared/Net/LoopbackNetwork.hpp>

#include <gtest/gtest.h>

#include <concepts>

namespace vw::client {
namespace {

using namespace inventory;

constexpr PeerId kServer{1000};
constexpr EntryId kNotes{5};

class InventoryErrandTest : public testing::Test {
protected:
    void pass() {
        server_.poll([&](PeerId, packets::Channel channel, ByteView frame) {
            packets::ServerDispatcher::dispatch(channel, frame,
                                                [&](const auto& packet) { hear(packet); });
        });
        static_cast<void>(visit_.receive());
        if (errand_) {
            visit_.run(*errand_);
        }
    }
    void hear(const auto& packet) {
        using Packet = std::remove_cvref_t<decltype(packet)>;
        if constexpr (std::same_as<Packet, packets::VWInventoryLookPacket>) {
            looks_.push_back(packet);
        } else if constexpr (std::same_as<Packet, packets::VWInventoryRequestPacket>) {
            asked_.push_back(packet);
        } else if constexpr (std::same_as<Packet, packets::VWInventoryReadPacket>) {
            reads_.push_back(packet);
        }
    }
    void enter(PersonId person = PersonId{1}) {
        tell(packets::VWWelcomePacket{PlayerId{5}, 30, kCities.place(0, 0, {512, 0, 512}), person});
        pass();
        pass();
    }
    void tell(const auto& packet) { server_.send(kAnnsHeadset, packet); }
    void tell(InventoryPage page) {
        page.look = looks_.back().request();
        tell(packets::VWInventoryPagePacket{std::move(page)});
        pass();
    }
    static ShownEntry entry(std::uint64_t id, const std::string& name) {
        return {.entry = {.id = EntryId{id}, .folder = kNotes, .kind = EntryKind::Note, .name = name},
                .maker = {},
                .lies_in = {}};
    }

    static constexpr PeerId kAnnsHeadset{1};

    net::LoopbackNetwork network_;
    net::LoopbackTransport server_ = network_.attach(kServer);
    net::LoopbackTransport client_ = network_.attach(kAnnsHeadset);
    std::uint32_t visits_ = 0;
    WorldVisit<net::LoopbackTransport> visit_{client_, kServer, visits_, "Ann"};
    InventoryLink link_;
    std::optional<InventoryErrand> errand_{std::in_place, link_};
    std::vector<packets::VWInventoryLookPacket> looks_;
    std::vector<packets::VWInventoryRequestPacket> asked_;
    std::vector<packets::VWInventoryReadPacket> reads_;
};

TEST_F(InventoryErrandTest, ShowsTheFolderThatIsOpen) {
    link_.look_at(OpenFolder{kNotes});
    enter();
    ASSERT_EQ(looks_.size(), 1U) << "once for each visit";
    EXPECT_EQ(looks_.back().what(), InventoryLook{OpenFolder{kNotes}});

    tell(InventoryPage{.starts_over = true,
                       .is_complete = true,
                       .path = {{kNotes, "Notes"}},
                       .put = {entry(100, "List"), entry(101, "Plan")}});
    EXPECT_TRUE(link_.view()->is_connected);
    EXPECT_TRUE(link_.view()->is_complete);
    EXPECT_EQ(link_.view()->folder(), kNotes);
    ASSERT_EQ(link_.view()->entries.size(), 2U);

    const auto before = link_.view();
    tell(InventoryPage{.is_complete = true, .put = {entry(101, "New plan")}, .gone = {EntryId{100}}});
    ASSERT_EQ(link_.view()->entries.size(), 1U);
    EXPECT_EQ(link_.view()->entries.front().entry.name, "New plan");
    EXPECT_EQ(before->entries.size(), 2U) << "whoever reads it is not disturbed";
}

TEST_F(InventoryErrandTest, PagesOfAnEarlierLookAreTooLate) {
    link_.look_at(OpenFolder{kNotes});
    enter();
    const auto late = looks_.back().request();
    link_.look_at(SearchFor{"plan"});
    pass();
    pass();
    tell(packets::VWInventoryPagePacket{
        {.look = late, .starts_over = true, .is_complete = true, .put = {entry(100, "List")}}});
    pass();
    EXPECT_TRUE(link_.view()->entries.empty());
    tell(InventoryPage{.starts_over = true, .is_complete = true, .put = {entry(101, "Plan")}});
    EXPECT_TRUE(link_.view()->is_search());
    EXPECT_EQ(link_.view()->entries.size(), 1U);
}

TEST_F(InventoryErrandTest, TellsWhatBecameOfEachWish) {
    enter();
    const auto make = link_.wish(InventoryRequest{MakeFolder{kTop, "House"}});
    const auto rename = link_.wish(InventoryRequest{RenameEntry{kNotes, "Mine"}});
    const auto read = link_.wish(EntryId{100});
    pass();
    pass();
    ASSERT_EQ(asked_.size(), 2U);
    ASSERT_EQ(reads_.size(), 1U);
    EXPECT_EQ(link_.take_outcome(make), std::nullopt);
    tell(packets::VWLandAnswerPacket::done(asked_[0].request(), 123));
    tell(packets::VWLandAnswerPacket::refused(asked_[1].request(), land::Refusal::HomeFolder));
    tell(packets::VWInventoryContentPacket{reads_[0].request(), ByteBuffer(3)});
    pass();
    EXPECT_EQ(link_.take_outcome(make), (InventoryOutcome{.made = EntryId{123}}));
    EXPECT_EQ(link_.take_outcome(make), std::nullopt) << "only once";
    EXPECT_EQ(link_.take_outcome(rename)->refusal, land::Refusal::HomeFolder);
    EXPECT_EQ(link_.take_outcome(read)->content.size(), 3U);
}

TEST_F(InventoryErrandTest, NothingWaitsForEverWhenTheConnectionBreaks) {
    link_.look_at(OpenFolder{kNotes});
    enter();
    tell(InventoryPage{.starts_over = true, .is_complete = true, .put = {entry(100, "List")}});
    const auto sent = link_.wish(InventoryRequest{EmptyTrash{}});
    pass();
    const auto unsent = link_.wish(InventoryRequest{EmptyTrash{}});
    errand_.reset();
    EXPECT_TRUE(link_.take_outcome(sent)->is_lost);
    EXPECT_TRUE(link_.take_outcome(unsent)->is_lost);
    EXPECT_FALSE(link_.view()->is_connected);
    EXPECT_EQ(link_.view()->entries.size(), 1U) << "it can still be read";
    EXPECT_TRUE(link_.take_outcome(link_.wish(InventoryRequest{EmptyTrash{}}))->is_lost);

    errand_.emplace(link_);
    pass();
    pass();
    ASSERT_EQ(looks_.size(), 2U);
    EXPECT_EQ(looks_.back().what(), InventoryLook{OpenFolder{kNotes}});
    EXPECT_EQ(asked_.size(), 1U) << "old wishes would come as a surprise";
}

TEST_F(InventoryErrandTest, KnowsAGuest) {
    enter(PersonId{});
    EXPECT_TRUE(link_.view()->is_guest);
}

}  // namespace
}  // namespace vw::client
