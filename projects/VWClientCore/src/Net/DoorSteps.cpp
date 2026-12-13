#include <VWClientCore/Net/DoorSteps.hpp>

namespace vw::client {

void DoorSteps::tell(std::string_view step) {
    {
        const std::scoped_lock lock{mutex_};
        if (is_given_up_) {
            throw GivenUp{};
        }
        last_ = {std::string{step}, last_.number + 1};
        if (is_quiet_ && !said_.insert(last_.step).second) {
            return;
        }
    }
    log_(step);
}

void DoorSteps::give_up() {
    const std::scoped_lock lock{mutex_};
    is_given_up_ = true;
}

void DoorSteps::hush(bool is_quiet) {
    const std::scoped_lock lock{mutex_};
    if (std::exchange(is_quiet_, is_quiet) != is_quiet) {
        said_.clear();
    }
}

DoorSteps::Last DoorSteps::last() const {
    const std::scoped_lock lock{mutex_};
    return last_;
}

}  // namespace vw::client
