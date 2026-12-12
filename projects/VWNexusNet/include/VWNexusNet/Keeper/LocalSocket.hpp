#pragma once

#include <VWShared/Net/Socket.hpp>

#include <sys/types.h>

#include <filesystem>
#include <optional>

namespace vw::nexus {

/// Connections between programs of one machine, through a name in its file system.
class LocalSocket {
public:
    /// Takes the place of a socket that an earlier run has left there. Throws
    /// std::runtime_error when it cannot.
    [[nodiscard]] static net::Socket listen(const std::filesystem::path& path);

    /// Throws std::runtime_error when nobody listens.
    [[nodiscard]] static net::Socket connect(const std::filesystem::path& path);

    /// The next connection that waits, if any.
    [[nodiscard]] static std::optional<net::Socket> accept(const net::Socket& listener);

    /// Who is on the other side, as the system saw it. Nothing when it cannot tell.
    [[nodiscard]] static std::optional<uid_t> user_of(const net::Socket& connection);
};

}  // namespace vw::nexus
