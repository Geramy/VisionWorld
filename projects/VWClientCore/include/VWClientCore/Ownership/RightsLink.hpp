#pragma once

#include <VWClientCore/Ownership/Visitors.hpp>
#include <VWShared/Core/Ids.hpp>
#include <VWShared/Land/LandAccess.hpp>
#include <VWShared/Land/LandRequest.hpp>

#include <cstddef>
#include <memory>
#include <mutex>
#include <optional>
#include <string>
#include <string_view>
#include <utility>
#include <variant>
#include <vector>

namespace vw::client {

/// Carries what the player wants to change about who may do what on a piece of land to the
/// network thread, and what is true there back. Any thread may call anything: each call
/// holds the lock only to swap a few words.
class RightsLink {
public:
    /// The land that the rights page is about.
    struct Place {
        AreaId area{};
        std::string city;
        /// Groups have no friends.
        bool is_of_group = false;
        /// Otherwise the player only manages it.
        bool is_own = false;
    };
    struct View {
        Place place;
        /// Empty until the server has said it.
        std::optional<land::LandAccess> access;
    };
    struct LetIn {
        AreaId area{};
        Visitors who = Visitors::Everyone;
    };
    /// Land to learn about, or something to change.
    using Wish = std::variant<AreaId, LetIn, land::GiveRight>;

    /// From now on view() is about this land.
    void look_at(Place place) {
        const std::scoped_lock lock{mutex_};
        add(place.area);
        view_ = std::make_shared<const View>(View{std::move(place), {}});
    }
    void let_in(LetIn wanted) {
        const std::scoped_lock lock{mutex_};
        add(wanted);
    }
    /// Shows it at once, as if the server had agreed already. Only for the land that
    /// view() is about.
    void give(const land::GiveRight& right, std::string name) {
        const std::scoped_lock lock{mutex_};
        if (view_->access) {
            add(right);
            view_ = std::make_shared<const View>(
                View{view_->place, after(right, *view_->access, std::move(name))});
        }
    }

    /// Never null. It stays as it is when something new comes.
    [[nodiscard]] std::shared_ptr<const View> view() const {
        const std::scoped_lock lock{mutex_};
        return view_;
    }
    /// What became of let_in(), once, in English. Empty when there is nothing.
    [[nodiscard]] std::string take_notice() {
        const std::scoped_lock lock{mutex_};
        return std::exchange(notice_, {});
    }
    /// The same for what look_at() and give() could not do.
    [[nodiscard]] std::string take_problem() {
        const std::scoped_lock lock{mutex_};
        return std::exchange(problem_, {});
    }

    /// These are for the network thread.
    [[nodiscard]] std::vector<Wish> take_wishes() {
        const std::scoped_lock lock{mutex_};
        return std::exchange(wishes_, {});
    }
    /// Does nothing when the player looks at other land by now.
    void show(const land::LandAccess& access) {
        const std::scoped_lock lock{mutex_};
        if (access.area == view_->place.area) {
            view_ = std::make_shared<const View>(View{view_->place, access});
        }
    }
    void tell(std::string_view words) {
        const std::scoped_lock lock{mutex_};
        notice_ = words;
    }
    void tell_problem(std::string_view words) {
        const std::scoped_lock lock{mutex_};
        problem_ = words;
    }

private:
    /// Nobody taps more often than this while there is no connection.
    static constexpr std::size_t kMostWishes = 20;

    void add(Wish wanted) {
        if (wishes_.size() < kMostWishes) {
            wishes_.push_back(std::move(wanted));
        }
    }

    mutable std::mutex mutex_;
    std::shared_ptr<const View> view_ = std::make_shared<const View>();
    std::vector<Wish> wishes_;
    std::string notice_;
    std::string problem_;
};

}  // namespace vw::client
