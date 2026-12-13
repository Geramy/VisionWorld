#include <VWFiles/Arrival/IncomingFile.hpp>

namespace vw::files {

bool IncomingFile::add(std::uint32_t from, ByteView piece) {
    if (from != arrived() || piece.empty() || piece.size() > size_ - arrived()) {
        return false;
    }
    content_.insert(content_.end(), piece.begin(), piece.end());
    return true;
}

std::optional<ByteBuffer> IncomingFile::take() && {
    return is_complete() && Sha256::of(content_) == hash_ ? std::optional{std::move(content_)} : std::nullopt;
}

}  // namespace vw::files
