#include <VWClient/Render/PeopleShelf.hpp>

namespace vw::client {

std::optional<std::size_t> PeopleShelf::number_of(const avatar::AvatarLook& look) const {
    const auto& notes = *store_->notes();
    const auto place = [&](const PersonNote* note) {
        return note == nullptr ? std::nullopt : std::optional{static_cast<std::size_t>(note - notes.data())};
    };
    const auto dressed = place(PersonNote::worn_in(look, notes));
    return dressed && store_->is_broken(*dressed) ? place(PersonNote::named(look.person(), notes)) : dressed;
}

bool PeopleShelf::is_waiting_for(const avatar::AvatarLook& look) const {
    const auto number = number_of(look);
    return number && store_->is_coming(*number);
}

const PersonModel& PeopleShelf::model_of(PlayerId player, const avatar::AvatarLook* look) const {
    const auto chosen = look == nullptr ? std::nullopt : number_of(*look);
    const auto number = chosen ? *chosen : store_->pick(player);
    if (const auto* model = store_->use(number, player)) {
        return *model;
    }
    store_->want(number);
    return store_->stand_in(player);
}

}  // namespace vw::client
