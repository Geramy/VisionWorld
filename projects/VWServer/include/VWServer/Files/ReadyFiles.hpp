#pragma once

#include <VWServer/Files/FileErrands.hpp>

#include <cstdint>
#include <list>

namespace vw::server {

/// The files that were used last, so that a crowd that comes to one place reads them from the
/// disk once.
class ReadyFiles {
public:
    explicit ReadyFiles(std::uint64_t room) : room_(room) {}

    /// Null when it is not here.
    [[nodiscard]] FileContent find(const files::FileHash& hash);
    void add(const files::FileHash& hash, FileContent content);
    void remove(const files::FileHash& hash);

private:
    struct Ready {
        files::FileHash hash;
        FileContent content;
    };

    std::uint64_t room_;
    std::uint64_t used_ = 0;
    /// The last used first.
    std::list<Ready> files_;
};

}  // namespace vw::server
