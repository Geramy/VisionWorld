#pragma once

#include <VWFiles/Shelf/FileName.hpp>
#include <VWShared/Core/Bytes.hpp>
#include <VWShared/Files/FileKind.hpp>

#include <cstdint>
#include <atomic>
#include <deque>
#include <map>
#include <memory>
#include <mutex>
#include <optional>

namespace vw::client {

/// Between the app and the network thread: files to send to the world and files to fetch from
/// it. It outlives a visit, and what was not finished goes on in the next one.
class FileLink {
public:
    using Content = std::shared_ptr<const ByteBuffer>;

    struct Sending {
        files::FileHash hash;
        files::FileKind kind;
        Content content;
    };
    struct Fetching {
        files::FileHash hash;
        /// As whoever refers to the file says.
        std::uint32_t size;
    };

    /// How a file does that was given to `send`.
    struct Progress {
        std::uint32_t sent = 0;
        /// Empty while it is on its way.
        std::optional<files::FileState> end;
    };
    /// What came of a file that was given to `fetch`.
    struct Fetched {
        files::FileHash hash;
        /// Null when the world does not have it, or not as it was described.
        Content content;
        /// The world looks for it, so it is worth asking again soon.
        bool is_sought = false;
    };

    void send(Sending file);
    [[nodiscard]] Progress progress_of(const files::FileHash& hash) const;
    /// Whoever sent it wants to know nothing more of it. What has not left yet never will.
    void forget(const files::FileHash& hash);

    /// Asking twice for the same is asking once.
    void fetch(const Fetching& file);
    [[nodiscard]] std::optional<Fetched> take_fetched();

    /// What the world asks this device for, as it lost it. Nothing while the device may not
    /// help others.
    [[nodiscard]] std::optional<files::FileHash> take_asked();
    /// Sends what `take_asked` gave. Nobody needs to look after it.
    void help(const files::FileHash& hash, Content content);
    /// Whether this device gives others what it has. It does unless told otherwise.
    void set_helps(bool helps) { helps_ = helps; }

    /// For the network thread.
    void ask(const files::FileHash& hash);
    /// The first that has no end yet.
    [[nodiscard]] std::optional<Sending> next_to_send() const;
    void note(const files::FileHash& hash, const Progress& progress);
    [[nodiscard]] std::optional<Fetching> next_to_fetch() const;
    void settle(Fetched file);

private:
    struct Sent {
        Sending file;
        Progress progress;
        bool is_help = false;
    };

    mutable std::mutex mutex_;
    std::deque<Sent> sending_;
    std::deque<Fetching> fetching_;
    std::deque<Fetched> fetched_;
    std::deque<files::FileHash> asked_;
    std::atomic<bool> helps_ = true;
};

}  // namespace vw::client
