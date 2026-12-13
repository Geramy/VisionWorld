#pragma once

#include <VWBot/Story/Storyteller.hpp>
#include <VWBot/Things/SampleTable.hpp>
#include <VWClientCore/Files/FileErrand.hpp>
#include <VWClientCore/Import/ImportUpload.hpp>
#include <VWScanCore/Pack/ModelFile.hpp>
#include <VWShared/Inventory/HomeFolders.hpp>
#include <VWShared/Inventory/InventoryRequest.hpp>
#include <VWShared/Packets/Objects/ModelWire.hpp>
#include <VWShared/Things/CityFrame.hpp>
#include <VWShared/Things/ThingRequest.hpp>

#include <algorithm>
#include <memory>
#include <string>
#include <utility>
#include <vector>

namespace vw::bot {

/// Ann imports a table and puts it into her city, and Bob gets all that he needs to draw it.
template <typename Transport>
class ModelStory {
public:
    using Client = client::WorldClient<Transport>;

    ModelStory(Client& ann, Client& bob, const land::CityPlace& city,
               typename Storyteller<Transport>::LetTimePass let_time_pass)
        : ann_(ann),
          bob_(bob),
          city_(city),
          story_([this, pass = std::move(let_time_pass)] {
              const auto step = pass();
              anns_.run(ann_);
              bobs_.run(bob_);
              now_ += step;
              return step;
          }) {}

    /// Returns what went wrong.
    [[nodiscard]] std::vector<std::string> import() {
        const auto claim = story_.answer_to(ann_, land::ClaimCity{.place = city_, .name = "Story"}, "claiming a city");
        if (claim && claim->refusal() && claim->refusal() != land::Refusal::AlreadyOwner) {
            story_.complain("Ann gets no city");
        }
        go_there();
        bring_files();
        story_.ask(ann_,
                   inventory::KeepItem{inventory::HomeFolders::kThings, inventory::EntryKind::Thing, "Table",
                                       packets::ModelWire::bytes_of(table_.form)},
                   "Ann keeps the table in her inventory");
        story_.ask(ann_, things::ThingRequest{things::PlaceThing{city_, form(), pose()}}, "Ann puts the table down");
        look();
        return story_.take_problems();
    }

    /// Returns what is not as `import` left it.
    [[nodiscard]] std::vector<std::string> verify() {
        go_there();
        look();
        return story_.take_problems();
    }

private:
    static constexpr float kEast = 236.0F;
    static constexpr float kSouth = 424.0F;
    static constexpr float kAhead = 4.0F;

    void go_there() {
        for (auto* who : {&ann_, &bob_}) {
            story_.travel(*who, at(0.0F));
        }
        story_.expect("there is ground to build on", [&] { return ann_.land().height_at(at(kAhead)).has_value(); });
    }

    void bring_files() {
        client::ImportUpload upload{anns_link_, table_.files};
        story_.expect("the files of the table go into the world", [&] {
            upload.tend(now_);
            return upload.is_done() || upload.end();
        });
        if (upload.end()) {
            story_.complain("the world did not take the table: " +
                            std::string{client::ImportUpload::words_for(*upload.end())});
        }
    }

    void look() {
        story_.expect("Bob sees the table", [&] {
            return std::ranges::any_of(bob_.known().things.squares(), [&](const auto& square) {
                return std::ranges::any_of(*square.second, [&](const auto& thing) { return thing.form == form(); });
            });
        });
        const auto bytes = fetched({table_.form.file, table_.form.bytes}, "Bob gets the shape of the table");
        const auto file = bytes ? scan::ModelFile::read(*bytes) : std::nullopt;
        if (!file) {
            story_.complain("what Bob got is not a model");
            return;
        }
        for (const auto& page : file->facts(*bytes).pages) {
            static_cast<void>(fetched({page.file, page.bytes}, "Bob gets the pictures of the table"));
        }
    }

    client::FileLink::Content fetched(const client::FileLink::Fetching& file, const std::string& what) {
        bobs_link_->fetch(file);
        client::FileLink::Content content;
        story_.expect(what, [&] {
            const auto arrived = bobs_link_->take_fetched();
            content = arrived && arrived->hash == file.hash ? arrived->content : nullptr;
            return content != nullptr;
        });
        return content;
    }

    [[nodiscard]] wire::WorldPosition at(float ahead) const {
        return {city_.x, city_.z, wire::Vec3{kEast, 0.0F, kSouth - ahead}};
    }
    [[nodiscard]] things::ThingForm form() const { return {.size = table_.form.made, .model = table_.form}; }
    [[nodiscard]] things::ThingPose pose() const {
        const auto ground = ann_.land().height_at(at(kAhead)).value_or(0.0F);
        const auto middle = ground + table_.form.made.metres().y / 2.0F;
        return {.place = things::ThingPlace::at(things::CityFrame{city_}.local(at_height(at(kAhead), middle)))};
    }

    Client& ann_;
    Client& bob_;
    land::CityPlace city_;
    const SampleTable table_ = SampleTable::make();
    std::shared_ptr<client::FileLink> anns_link_ = std::make_shared<client::FileLink>();
    std::shared_ptr<client::FileLink> bobs_link_ = std::make_shared<client::FileLink>();
    client::FileErrand anns_{*anns_link_};
    client::FileErrand bobs_{*bobs_link_};
    TimePoint now_{};
    Storyteller<Transport> story_;
};

}  // namespace vw::bot
