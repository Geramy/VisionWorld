#include <VWClient/Graphics/LatePictures.hpp>

#include <atomic>

namespace vw::client {
namespace {

std::atomic<bool> is_late{false};
std::atomic<bool> has_news{false};

}  // namespace

void LatePictures::note(bool come_late) {
    if (is_late.exchange(come_late) != come_late) {
        has_news = come_late;
    }
}

bool LatePictures::come() {
    return is_late;
}

bool LatePictures::take_news() {
    return has_news.exchange(false);
}

}  // namespace vw::client
