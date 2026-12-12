#include <VWShared/Net/FrameReader.hpp>

#include <VWShared/Packets/Core/FrameLimits.hpp>

#include <flatbuffers/base.h>

#include <cstddef>
#include <iterator>

namespace vw::net {

void FrameReader::append(ByteView frame, ByteBuffer& stream) {
    std::byte length[sizeof(Length)];
    flatbuffers::WriteScalar(length, static_cast<Length>(frame.size()));
    stream.insert(stream.end(), std::begin(length), std::end(length));
    stream.insert(stream.end(), frame.begin(), frame.end());
}

void FrameReader::push(ByteView bytes) {
    waiting_.erase(waiting_.begin(), waiting_.begin() + static_cast<std::ptrdiff_t>(taken_));
    taken_ = 0;
    waiting_.insert(waiting_.end(), bytes.begin(), bytes.end());
}

std::optional<ByteBuffer> FrameReader::next() {
    const auto rest = ByteView{waiting_}.subspan(taken_);
    if (is_broken_ || rest.size() < sizeof(Length)) {
        return std::nullopt;
    }
    const std::size_t length = flatbuffers::ReadScalar<Length>(rest.data());
    if (length == 0 || length > packets::kMaxReliableFrameBytes) {
        is_broken_ = true;
        return std::nullopt;
    }
    if (rest.size() < sizeof(Length) + length) {
        return std::nullopt;
    }
    const auto frame = rest.subspan(sizeof(Length), length);
    taken_ += sizeof(Length) + length;
    return ByteBuffer{frame.begin(), frame.end()};
}

}  // namespace vw::net
