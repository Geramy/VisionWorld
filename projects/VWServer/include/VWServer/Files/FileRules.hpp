#pragma once

#include <VWLand/Models/ModelRules.hpp>
#include <VWShared/Avatar/SkinFile.hpp>
#include <VWShared/Core/TickClock.hpp>
#include <VWShared/Files/FileKind.hpp>
#include <VWShared/Things/ImportLimits.hpp>

#include <chrono>
#include <cstddef>
#include <cstdint>

namespace vw::server {

/// What this world takes of what people import, and how it gives it to others.
struct FileRules {
    /// One person may import without end, unless VW_FILES_PERSON_MB or VW_FILES_PERSON_PER_DAY
    /// are set. VW_FILES_UNUSED_DAYS says when a model goes that nobody uses. Throws std::invalid_argument for no number.
    [[nodiscard]] static FileRules from_environment();

    std::uint32_t max_model_bytes = things::ImportLimits::kShapeBytes;
    std::uint32_t max_page_bytes = things::ImportLimits::kPageBytes;
    [[nodiscard]] std::uint32_t max_bytes(files::FileKind kind) const {
        switch (kind) {
            case files::FileKind::Model: return max_model_bytes;
            case files::FileKind::Page: return max_page_bytes;
            case files::FileKind::Skin: return avatar::SkinFile::kBytes;
        }
        return 0;
    }

    /// What one person may have in the world. See also land::ModelRules.
    land::ModelRules models;

    /// Of files that are still arriving or wait to be stored, of everyone together.
    std::uint64_t max_arriving_bytes = std::uint64_t{512} << 20U;
    /// Of files that were sent lately and may be asked for again.
    std::uint64_t ready_bytes = std::uint64_t{256} << 20U;

    /// What came without a model that needs it goes after this time.
    std::chrono::hours orphans_for{24};
    /// Nothing is added while this much waits for a player, so that words and steps of the
    /// world never wait long behind a file.
    std::size_t max_unsent_bytes = std::size_t{48} << 10U;
};

}  // namespace vw::server
