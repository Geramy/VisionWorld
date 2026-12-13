#include <VWClientCore/Ownership/CityName.hpp>

#include <utility>
#include <variant>

namespace vw::client {

std::string_view CityName::page_for(const land::LandRequest& request) {
    return std::holds_alternative<land::RenameCity>(request) ? "rename" : "claim";
}

land::LandRequest CityName::put_in(land::LandRequest request, std::string name) {
    std::visit(
        [&](auto& wish) {
            if constexpr (requires { wish.name; }) {
                wish.name = std::move(name);
            }
        },
        request);
    return request;
}

}  // namespace vw::client
