#include <VWClient/Render/SkinWorkshop.hpp>

#include <VWClient/Look/SkinShelf.hpp>
#include <VWClient/Render/SkinTailor.hpp>

#include <optional>
#include <utility>

namespace vw::client {
namespace {

/// What its pictures depend on. While somebody drags a slider of the body they stay the same.
avatar::AvatarLook recipe_of(const avatar::AvatarLook& look) {
    avatar::AvatarLook recipe;
    recipe.set_person(look.person());
    recipe.set_painted_skin(look.painted_skin());
    recipe.wear(avatar::LookSlot::Outfit, {.id = look.item(avatar::LookSlot::Outfit).id});
    return recipe;
}

}  // namespace

struct SkinWorkshop::Table {
    id<MTLDevice> device;
    id<MTLLibrary> shaders;
    NSURL* folder;
    std::optional<SkinTailor> tailor{};

    [[nodiscard]] std::shared_ptr<const PersonSkin> make(const avatar::AvatarLook& look, const PersonModel& model,
                                                         std::shared_ptr<PictureLibrary> library) {
        auto* const kept = SkinShelf::of_this_device();
        const auto pages = kept == nullptr ? std::nullopt : kept->read(*look.painted_skin());
        if (!pages) {
            return nullptr;
        }
        if (!tailor) {
            tailor.emplace(device, shaders, folder);
        }
        return tailor->fit(look, *pages, model, std::move(library));
    }
};

SkinWorkshop::SkinWorkshop(id<MTLDevice> device, id<MTLLibrary> shaders, const PeopleShelf& shelf, NSURL* folder)
    : shelf_(shelf),
      table_(std::make_shared<Table>(device, shaders, folder)),
      queue_(dispatch_queue_create("Skins", dispatch_queue_attr_make_with_qos_class(
                                                DISPATCH_QUEUE_SERIAL, QOS_CLASS_USER_INITIATED, 0))) {}

void SkinWorkshop::follow(const PeopleShelf& shelf) {
    if (shelf == shelf_) {
        return;
    }
    shelf_ = shelf;
    wearers_.clear();
}

std::shared_ptr<const PersonSkin> SkinWorkshop::skin_of(PlayerId player, const Look& look) {
    if (look == nullptr || !look->painted_skin()) {
        return nullptr;
    }
    auto& wearer = wearers_[player];
    wearer.seen_in = frame_;
    if (wearer.look != look) {
        wearer.look = look;
        wearer.recipe = std::make_shared<const avatar::AvatarLook>(recipe_of(*look));
    }
    if (wearer.fitting->want(wearer.recipe)) {
        const auto fitting = wearer.fitting;
        const auto table = table_;
        const auto shelf = shelf_;
        dispatch_async(queue_, ^{
          fitting->work([&](const avatar::AvatarLook& wanted) {
              return table->make(wanted, shelf.model_of(player, &wanted), shelf.pictures());
          });
        });
    }
    return wearer.fitting->made();
}

void SkinWorkshop::end_frame() {
    std::erase_if(wearers_, [&](const auto& entry) { return entry.second.seen_in != frame_; });
    ++frame_;
}

}  // namespace vw::client
