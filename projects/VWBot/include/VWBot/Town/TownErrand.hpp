#pragma once

#include <VWBot/Town/TownBuilder.hpp>
#include <VWShared/Core/CommandLine.hpp>

#include <chrono>
#include <cstdio>
#include <stdexcept>
#include <string>
#include <thread>

namespace vw::bot {

/// One visit of the builder, for a program that a person starts: `--do build`, or `remove`, or
/// `leave`, which also gives the land up.
template <typename Transport>
class TownErrand {
public:
    static constexpr const char* kUsage = "--do build|remove|leave";

    using Pace = typename TownBuilder<Transport>::Pace;

    explicit TownErrand(const CommandLine& line, Pace pace = TownBuilder<Transport>::kAllowed)
        : deed_(line.text("do", "")), pace_(pace) {
        if (deed_ != "build" && deed_ != "remove" && deed_ != "leave") {
            throw std::invalid_argument("--do must say what to do");
        }
    }

    /// Returns what the program returns: 0 when all is as it should be.
    [[nodiscard]] int run(Transport& transport) const {
        using Clock = std::chrono::steady_clock;
        client::WorldClient<Transport> client{transport, Transport::kServer};
        client.join("Town builder");
        const auto pass = [&] {
            constexpr std::chrono::milliseconds kStep{20};
            std::this_thread::sleep_for(kStep);
            client.receive();
            transport.flush();
            return kStep;
        };
        const auto started_at = Clock::now();
        while (!client.is_joined()) {
            pass();
            if (Clock::now() - started_at > std::chrono::seconds{60}) {
                throw std::runtime_error("the world does not let the builder in");
            }
        }
        TownBuilder<Transport> builder{client, pass, pace_};
        const auto done = deed_ == "build" ? builder.build() : builder.remove(deed_ == "leave");
        std::printf("%zu things placed, %zu taken away, and %zu stand. It took %.0f s\n", done.placed, done.removed,
                    done.standing, std::chrono::duration<double>(Clock::now() - started_at).count());
        for (const auto& problem : done.problems) {
            std::printf("%s\n", problem.c_str());
        }
        return done.problems.empty() ? 0 : 1;
    }

private:
    std::string deed_;
    Pace pace_;
};

}  // namespace vw::bot
