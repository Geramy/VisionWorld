#include <VWBot/App/BotOptions.hpp>
#include <VWBot/Crowd/Crowd.hpp>
#include <VWClientCore/Net/SocketVisitor.hpp>
#include <VWShared/Core/OpenFileLimit.hpp>
#include <VWShared/Core/StopSignal.hpp>

#include <chrono>
#include <cstdio>
#include <exception>
#include <span>

namespace {

constexpr std::chrono::seconds kConnectTimeout{5};

}  // namespace

/// Returns 0 when every bot was content, 1 when one was not, 2 when they could
/// not start.
int main(int argc, char** argv) {
    try {
        vw::StopSignal::listen();
        vw::OpenFileLimit::raise();
        const std::span<const char* const> arguments{argv + 1, static_cast<std::size_t>(argc - 1)};
        const auto options = vw::bot::BotOptions::from(
            {arguments, {"host", "port", "count", "seconds", "behaviour", "hands", "people",
                                         "agree-after", "answer-after", "echo-after",
                                         "min-updates"}});
        if (options.count == 0) {
            throw std::invalid_argument("--count must be at least 1");
        }
        vw::bot::Crowd<vw::client::SocketVisitor> crowd{options, [&options, bot = 0U]() mutable {
            return vw::client::SocketVisitor{
                vw::net::SocketTransport::connect(options.host, options.port, kConnectTimeout),
                options.person_of(bot++)};
        }};
        crowd.run();
        return crowd.report() ? 0 : 1;
    } catch (const std::invalid_argument& error) {
        std::fprintf(stderr, "%s\nUsage: %s\n", error.what(), vw::bot::BotOptions::kUsage);
    } catch (const std::exception& error) {
        std::fprintf(stderr, "%s\n", error.what());
    }
    return 2;
}
