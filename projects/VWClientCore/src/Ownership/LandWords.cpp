#include <VWClientCore/Ownership/LandWords.hpp>

namespace vw::client {

std::string_view in_words(land::Refusal refusal) {
    using land::Refusal;
    switch (refusal) {
        case Refusal::NoSuchArea:
            return "This piece of land has changed. Look at it again.";
        case Refusal::NotYours:
            return "This is not yours to change.";
        case Refusal::Taken:
            return "Someone owns this land already.";
        case Refusal::HasFreeCity:
            return "You or someone on this headset already has a free city.";
        case Refusal::BadName:
            return "Please choose another name.";
        case Refusal::BadPrice:
            return "Please choose another price.";
        case Refusal::BadLimits:
            return "Those limits are not possible.";
        case Refusal::BadPiece:
            return "Choose a part of this land, but not all of it.";
        case Refusal::TooNarrow:
            return "Every piece has to be at least 32 metres wide.";
        case Refusal::InPieces:
            return "Every piece has to hang together.";
        case Refusal::DifferentCities:
            return "These pieces are in different cities.";
        case Refusal::DifferentOwners:
            return "These pieces have different owners.";
        case Refusal::DifferentUse:
            return "A road and other land cannot be joined.";
        case Refusal::NotTouching:
            return "These pieces do not touch.";
        case Refusal::NoPublicAccess:
            return "Someone would have no way to their land. Make a road first.";
        case Refusal::AlreadyOwner:
            return "This land has that owner already.";
        case Refusal::WrongKind:
            return "That does not work with this kind of land.";
        case Refusal::AlreadyMember:
            return "This person is in the group already.";
        case Refusal::NotMember:
            return "This person is not in the group.";
        case Refusal::NotInvited:
            return "You need an invitation to this group.";
        case Refusal::NoSuchPerson:
            return "You are here as a guest, or this person is unknown.";
        case Refusal::Suspended:
            return "This account is suspended.";
        case Refusal::NoSuchGroup:
            return "This group does not exist.";
        case Refusal::NoSuchRole:
            return "This role does not exist.";
        case Refusal::HeadsOnly:
            return "Only the heads of the group can do this.";
        case Refusal::LastHead:
            return "Make someone else head of the group first.";
        case Refusal::TooMany:
            return "There are too many of them already.";
        case Refusal::RightNotHeld:
            return "You cannot give or take a right that you do not have.";
        case Refusal::TooWide:
            return "That cannot be open to everyone.";
        case Refusal::RunsTheLand:
            return "Owners and managers cannot be banned here.";
        case Refusal::StillOwnsLand:
            return "The group has to give its land away first.";
        case Refusal::Busy:
            return "Many people are changing things right now. Try again soon.";
        case Refusal::Overtaken:
            return "Someone else changed this first. Look at it again.";
        case Refusal::NotStored:
            return "This could not be saved, so nothing changed. Try again.";
        case Refusal::NoFreeCitiesNow:
            return "Many cities were claimed just now. Try again in an hour.";
        case Refusal::KeptForAll:
            return "New people arrive here, so this city stays free for everyone.";
        case Refusal::TooOften:
            return "Please wait a moment before you try again.";
        case Refusal::YouBlocked:
            return "You blocked this person. Unblock them first.";
        case Refusal::AskedOnce:
            return "You will lose this land for good. Choose it again if you are sure.";
        case Refusal::NoSuchItem:
            return "You cannot wear this here.";
        case Refusal::NoSuchEntry:
            return "This is not there any more.";
        case Refusal::HomeFolder:
            return "Everyone has this folder. It stays as it is.";
        case Refusal::IntoItself:
            return "A folder cannot go into itself.";
        case Refusal::TooDeep:
            return "There are too many folders inside each other.";
        case Refusal::InTrash:
            return "This is in the trash. Take it out first.";
        case Refusal::BadContent:
            return "This cannot be saved as it is.";
        case Refusal::NotAllowedHere:
            return "The owner of this land has not allowed you to build here.";
        case Refusal::TooHigh:
            return "The city does not allow things to stand that high.";
        case Refusal::OverTheEdge:
            return "This would reach over the edge of the city.";
        case Refusal::LandIsFull:
            return "There is no more room for things on this spot.";
        case Refusal::NoSuchThing:
            return "This thing is not here any more.";
        case Refusal::BadThing:
            return "Nothing can have that size or place.";
        case Refusal::TooFarAway:
            return "Go a little closer to build there.";
        case Refusal::ImportedEnough:
            return "You have imported as much as you can for now. Remove something you no longer "
                   "need, or try again tomorrow.";
        case Refusal::TakenAway:
            return "This was removed from the world.";
        case Refusal::NoRoomForCity:
            return "There is no room for a city here. Go further away from the others.";
    }
    return "That did not work.";
}

}  // namespace vw::client
