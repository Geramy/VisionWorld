#pragma once

#include <atomic>
#include <cstdint>
#include <list>
#include <mutex>
#include <string>
#include <thread>

namespace vw::storage {

/// A port on this machine that passes everything on to the database, until it is told
/// to fail.
class UnreliableLink {
public:
    enum class Mood : std::uint8_t {
        Good,
        /// Cuts all connections and takes no new ones.
        Cut,
        /// Keeps connections open, but nothing gets through.
        Silent,
    };

    /// `server` is the address of the database, with a port.
    explicit UnreliableLink(const std::string& server);
    ~UnreliableLink();

    UnreliableLink(const UnreliableLink&) = delete;
    UnreliableLink& operator=(const UnreliableLink&) = delete;

    void set(Mood mood) { mood_ = mood; }

    /// Lets the next question with this text through, and cuts the connection when the
    /// answer comes back.
    void lose_answer_to(const std::string& text);
    /// Cuts the connection instead of letting this question through.
    void lose_question(const std::string& text);

    /// What to add to an address to go through here.
    [[nodiscard]] std::string address() const;

private:
    struct Pair {
        int client = -1;
        int server = -1;
        bool loses_answer = false;
    };

    void work();
    void accept_client();
    /// False when the pair is to be closed.
    [[nodiscard]] bool pass_on(Pair& pair, int from, int to);
    [[nodiscard]] bool takes(std::string& wanted, const std::string& data);

    std::uint16_t server_port_ = 0;
    int listener_ = -1;
    std::uint16_t port_ = 0;
    std::atomic<Mood> mood_ = Mood::Good;
    std::atomic<bool> is_stopping_ = false;
    std::mutex mutex_;
    std::string lost_answer_;
    std::string lost_question_;
    std::list<Pair> pairs_;
    std::thread thread_;
};

}  // namespace vw::storage
