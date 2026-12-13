#include <VWNexusNet/Keeper/KeeperClient.hpp>
#include <VWShared/Core/CommandLine.hpp>

#include <chrono>
#include <cstdio>
#include <exception>
#include <map>
#include <span>
#include <stdexcept>
#include <string>

namespace {

using namespace vw::nexus;

constexpr const char* kUsage =
    "vw_keeper_ask --keeper socket --place helper|spare|certificate --key public key of the machine\n"
    "Prints the invite that the machine needs the first time. Its key has to be in\n"
    "helpers.txt or spares.txt of the keeper. Only the owner of the server may ask.\n"
    "With --place certificate it prints what a spare keeper needs to sign for others, for\n"
    "its file keeper.certificate. It has to be made while the first keeper lives.";
constexpr std::chrono::seconds kTimeout{30};

std::string ask(const vw::CommandLine& line) {
    const auto key = PublicKey::parse(line.text("key", ""));
    const std::map<std::string, KeeperRequest::Wish> wishes{
        {"helper", KeeperRequest::Wish::HelperPlace},
        {"spare", KeeperRequest::Wish::SparePlace},
        {"certificate", KeeperRequest::Wish::SpareCertificate}};
    const auto wish = wishes.find(line.text("place", ""));
    if (!key || wish == wishes.end()) {
        throw std::invalid_argument("--key and --place are needed");
    }
    return KeeperClient{line.text("keeper", ""), kTimeout}.require(
        {wish->second, key->bytes()}, (wish->first + " for this machine").c_str());
}

}  // namespace

int main(int argc, char** argv) {
    try {
        const std::span<const char* const> arguments{argv + 1, static_cast<std::size_t>(argc - 1)};
        const auto answer = ask({arguments, {"keeper", "place", "key"}});
        std::fwrite(answer.data(), 1, answer.size(), stdout);
        return 0;
    } catch (const std::invalid_argument& error) {
        std::fprintf(stderr, "%s\nUsage: %s\n", error.what(), kUsage);
    } catch (const std::exception& error) {
        std::fprintf(stderr, "%s\n", error.what());
    }
    return 2;
}
