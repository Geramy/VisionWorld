#pragma once

#include <string>
#include <utility>
#include <vector>

namespace vw::client {

/// What of the menu is open. It opens only in the world, always at its first page.
/// The pages themselves are also there before entering.
class MenuState {
public:
    /// `pages` are the names of all pages that exist.
    explicit MenuState(std::vector<std::string> pages) : known_(std::move(pages)) {}

    void enter_world();
    void leave_world();

    /// The same action opens and closes it. Does nothing outside the world.
    void toggle();
    void close();

    /// Opens it at a page, or at the first one for "". The same again closes it, as does
    /// pressing what the player went to themselves. Going back leads to the first page.
    void press(const std::string& page);
    /// The same, but never closes it.
    void open(const std::string& page);

    /// The pages from the first one down to the one that is seen, without the first.
    /// Unknown ones are left out, and going to a page that is open further up goes
    /// back to it.
    void show(const std::vector<std::string>& trail);

    [[nodiscard]] bool is_open() const { return is_open_; }
    [[nodiscard]] const std::vector<std::string>& trail() const { return trail_; }

private:
    [[nodiscard]] bool knows(const std::string& page) const;
    void start_over(bool is_open);

    std::vector<std::string> known_;
    std::vector<std::string> trail_;
    bool is_in_world_ = false;
    bool is_open_ = false;
    /// What was pressed to open it.
    std::string pressed_;
};

}  // namespace vw::client
