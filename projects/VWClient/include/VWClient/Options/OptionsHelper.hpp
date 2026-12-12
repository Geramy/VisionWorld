#pragma once

#include <VWClient/Options/OptionsLink.hpp>
#include <VWClientCore/World/TravelLink.hpp>
#include <VWShared/Land/CityPlace.hpp>

#include <functional>
#include <memory>
#include <mutex>
#include <string>

namespace vw::client {

/// Does on the main thread what the player chose in the world during one visit: it sends
/// them on their way, asks for land, and has the words for how that went.
class OptionsHelper : public std::enable_shared_from_this<OptionsHelper> {
public:
    /// What the app shows. Both are called on the main thread.
    struct Views {
        std::function<void(const OptionPage&)> show_options;
        /// Asks for the name of a new city; see claim().
        std::function<void()> ask_for_name;
    };

    [[nodiscard]] static std::shared_ptr<OptionsHelper> make(std::shared_ptr<TravelLink> travels,
                                                             Views views);

    /// For the drawing thread.
    [[nodiscard]] OptionsLink& link() { return link_; }

    /// These are for the main thread. Claims the city that the player chose last.
    void claim(std::string name);
    /// What became of something that they asked for, once, in English. Empty when there is
    /// nothing to say.
    [[nodiscard]] std::string take_notice();

private:
    OptionsHelper(std::shared_ptr<TravelLink> travels, Views views)
        : travels_(std::move(travels)), views_(std::move(views)) {}

    void add_travelling();
    void add_land();

    std::shared_ptr<TravelLink> travels_;
    Views views_;
    OptionsLink link_;
    std::mutex mutex_;
    land::CityPlace wanted_;
    std::string notice_;
};

}  // namespace vw::client
