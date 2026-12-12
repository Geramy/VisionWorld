#pragma once

#include <VWBot/App/BotOptions.hpp>
#include <VWBot/Crowd/Bot.hpp>
#include <VWShared/Net/SocketTransport.hpp>

#include <list>

namespace vw::bot {

/// Several bots visiting one server, each over its own connection.
class Crowd {
public:
    /// Connects every bot. Throws std::runtime_error when the server does not answer.
    explicit Crowd(const BotOptions& options);

    /// Runs until the time is up or the program is asked to stop, then leaves.
    void run();

    /// Prints what happened. True when every bot had the visit it should have had.
    [[nodiscard]] bool report() const;

private:
    void step(TimePoint now);

    BotOptions options_;
    std::list<Bot<net::SocketTransport>> bots_;
};

}  // namespace vw::bot
