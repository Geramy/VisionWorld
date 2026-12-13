#include "Trial.hpp"

#include <cstdio>
#include <cstdlib>
#include <exception>
#include <string_view>

int main(int argc, char** argv) {
    const std::string_view command = argc > 1 ? argv[1] : "";
    const auto number = [&](int at) {
        return argc > at ? std::strtoll(argv[at], nullptr, 10) : 0LL;
    };
    try {
        const auto address = vw::storage::DatabaseAddress::from_environment();
        if (address) {
            vw::storage::Trial trial{*address};
            if (command == "storm" && argc == 3) {
                return trial.storm(number(2));
            }
            if (command == "verify") {
                return trial.verify();
            }
            if (command == "measure" && argc == 5) {
                return trial.measure(number(2), static_cast<int>(number(3)),
                                     static_cast<int>(number(4)));
            }
        }
    } catch (const std::exception& error) {
        std::fprintf(stderr, "%s\n", error.what());
        return 1;
    }
    std::fputs("Usage: VW_DATABASE=... vw_storage_trial storm <cities> | verify < what storm "
               "printed | measure <cities> <parcels, at most 256> <things>\n"
               "Only for a database that may be filled with rubbish.\n",
               stderr);
    return 2;
}
