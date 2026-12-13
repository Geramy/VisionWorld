#include <VWNexusNet/Keeper/KeeperClient.hpp>
#include <VWShared/Core/CommandLine.hpp>

#include <chrono>
#include <cstdio>
#include <exception>
#include <span>
#include <stdexcept>
#include <string>

namespace {

using namespace vw::nexus;

constexpr const char* kUsage =
    "vw_keeper_ask --keeper socket --place helper|spare --key public key of the machine\n"
    "Prints the invite that the machine needs the first time. Its key has to be in\n"
    "helpers.txt or spares.txt of the keeper. Only the owner of the server may ask.";
constexpr std::chrono::seconds kTimeout{30};

std::string ask(const vw::CommandLine& line) {
    const auto key = PublicKey::parse(line.text("key", ""));
    const auto place = line.text("place", "");
    if (!key || (place != "helper" && place != "spare")) {
        throw std::invalid_argument("--key and --place are needed");
    }
    using Wish = KeeperRequest::Wish;
    const auto wish = place == "helper" ? Wish::HelperPlace : Wish::SparePlace;
    return KeeperClient{line.text("keeper", ""), kTimeout}.require({wish, key->bytes()},
                                                                   "invite for this machine");
}

}  // namespace

int main(int argc, char** argv) {
    try {
        const std::span<const char* const> arguments{argv + 1, static_cast<std::size_t>(argc - 1)};
        std::printf("%s\n", ask({arguments, {"keeper", "place", "key"}}).c_str());
        return 0;
    } catch (const std::invalid_argument& error) {
        std::fprintf(stderr, "%s\nUsage: %s\n", error.what(), kUsage);
    } catch (const std::exception& error) {
        std::fprintf(stderr, "%s\n", error.what());
    }
    return 2;
}
