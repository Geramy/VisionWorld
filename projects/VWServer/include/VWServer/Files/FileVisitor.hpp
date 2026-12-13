#pragma once

#include <VWFiles/Arrival/IncomingFile.hpp>
#include <VWShared/Core/Ids.hpp>
#include <VWShared/Files/FileKind.hpp>

#include <optional>
#include <set>

namespace vw::server {

/// What one player sends and waits for.
struct FileVisitor {
    struct Arriving {
        files::IncomingFile file;
        files::FileKind kind;
    };

    PersonId person{};
    std::optional<Arriving> arriving;
    /// Have arrived and are being checked and stored.
    std::set<files::FileHash> settling;
};

}  // namespace vw::server
