#include <VWClientCore/Ownership/RequestWords.hpp>

#include <VWClientCore/Ownership/LandWords.hpp>

#include <variant>

namespace vw::client {
namespace {

struct Done {
    std::string operator()(const land::ClaimCity& claim) const {
        return claim.name + " is yours now.";
    }
    std::string operator()(const land::SplitArea&) const { return "This is a parcel of its own now."; }
    std::string operator()(const land::MergeAreas&) const { return "The pieces are one now."; }
    std::string operator()(const land::GiveArea&) const { return "The land has a new owner now."; }
    std::string operator()(const land::SetRoad& road) const {
        return road.is_road ? "This is a public road now." : "This is no longer a road.";
    }
    std::string operator()(const land::GiveRight&) const { return "The rights are changed."; }
    std::string operator()(const land::BanPerson&) const { return "They cannot come here any more."; }
    std::string operator()(const land::UnbanPerson&) const { return "They can come here again."; }
    std::string operator()(const land::RenameCity& city) const {
        return "The city is called " + city.name + " now.";
    }
    std::string operator()(const land::LetGo&) const { return "This land is no longer yours."; }
};

}  // namespace

std::string what_became_of(const land::LandRequest& request,
                           const std::optional<land::Refusal>& refusal) {
    return refusal ? std::string{in_words(*refusal)} : std::visit(Done{}, request);
}

}  // namespace vw::client
