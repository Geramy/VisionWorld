#pragma once

#include <VWClientCore/Files/FileLink.hpp>
#include <VWShared/Core/Bytes.hpp>
#include <VWShared/Core/Sha256.hpp>

#include <cstddef>
#include <cstdint>
#include <map>

namespace vw::frame_times {

/// Files that a world would send, for an app that has none.
class ServedFiles {
public:
    /// Returns its name.
    Sha256::Digest add(ByteBuffer bytes);
    /// The same for a page of `size` bytes, each square of it in another shade of `color` (0xRRGGBB).
    Sha256::Digest add_page(std::size_t size, std::uint32_t color);

    /// The same for all files of a painted skin.
    Sha256::Digest add_skin(std::uint32_t color);

    /// Answers all that is asked for. True when there was something.
    bool serve(client::FileLink& link) const;

private:
    std::map<Sha256::Digest, client::FileLink::Content> files_;
};

}  // namespace vw::frame_times
