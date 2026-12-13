#pragma once

#include <VWFiles/Shelf/IFileShelf.hpp>
#include <VWFiles/Shelf/ShelfList.hpp>

#include <chrono>

namespace vw::files {

/// Makes space on a shelf that holds copies.
struct ShelfSpace {
    /// Keeps `content`. While it does not fit, those that `may_go(hash)` allows go, the ones that
    /// nobody needed for longest first.
    template <typename Shelf, typename MayGo>
    [[nodiscard]] static Keeping keep(IFileShelf<Shelf>& shelf, ByteView content, MayGo&& may_go) {
        using namespace std::chrono_literals;
        for (const std::chrono::seconds age : {7 * 24h, 24h, 1h, 1h / 60}) {
            const auto keeping = shelf.keep(content);
            if (keeping != Keeping::Full) {
                return keeping;
            }
            for (const auto& hash : shelf.untouched_since(ShelfList::now() - age)) {
                if (may_go(hash)) {
                    shelf.remove(hash);
                }
            }
        }
        return shelf.keep(content);
    }
};

}  // namespace vw::files
