#include "Trial.hpp"

#include <VWShared/Land/CityGrid.hpp>

#include <algorithm>
#include <chrono>
#include <csignal>
#include <cstdio>
#include <cstring>
#include <optional>
#include <thread>
#include <vector>

namespace vw::storage {
namespace {

using Clock = std::chrono::steady_clock;

/// Far enough from each other that the rows do not meet where the planet bends.
land::CityPlace square(std::int64_t number) {
    constexpr std::int64_t kPerRow = 500;
    static const land::CityGrid kGrid;
    return kGrid.at(static_cast<std::int32_t>(number % kPerRow - kPerRow / 2) * 2,
                    static_cast<std::int32_t>(number / kPerRow % kPerRow - kPerRow / 2) * 2);
}

/// As many cities as the database can take.
constexpr land::FreeCities kNoLimits{.per_person = 0, .per_device = 0, .per_hour = 0};

/// Enough to never run dry, and few enough to see the database come back.
constexpr std::int64_t kMostWaiting = 100;

constexpr things::ThingPlace kMiddle{.x = 1 << 25, .y = 0, .z = 1 << 25};

/// Above the ids of all areas that are made here.
constexpr std::uint64_t kFirstThing = 1ULL << 40U;

volatile std::sig_atomic_t should_stop = 0;

double milliseconds_since(Clock::time_point start) {
    return std::chrono::duration<double, std::milli>(Clock::now() - start).count();
}

land::Time now() {
    return std::chrono::floor<std::chrono::seconds>(std::chrono::system_clock::now());
}

/// One city with its owner, some parcels, the rights on them and things.
land::LandChanges city(std::int64_t number, std::int32_t parcels, std::int32_t things) {
    using namespace land;
    const auto base = static_cast<std::uint64_t>(number) * 1'000 + 1;
    const PersonId owner{base};
    const AreaId id{base};
    const auto place = square(number);
    LandChanges changes;
    changes.people.people.put.push_back({.id = owner, .name = {}, .suspended = {}});
    changes.land.cities.put.push_back(
        {.id = id, .place = place, .name = "City", .founder = owner, .limits = {}});
    auto rest = TileSet::whole_city();
    for (std::int32_t i = 0; i < parcels; ++i) {
        const auto tiles = TileSet::rectangle({.x = i % 16 * 4, .z = i / 16 * 4}, 4, 4);
        rest = rest - tiles;
        const AreaId parcel{base + 1 + static_cast<std::uint64_t>(i)};
        changes.land.areas.put.push_back({.id = parcel,
                                          .city = id,
                                          .place = place,
                                          .owner = owner,
                                          .tiles = tiles,
                                          .offer = {}});
        changes.access.put.push_back(AccessList::open_to_visitors(parcel));
    }
    changes.land.areas.put.push_back(
        {.id = id, .city = id, .place = place, .owner = owner, .tiles = rest, .offer = {}});
    changes.access.put.push_back(AccessList::open_to_visitors(id));
    for (std::int32_t i = 0; i < things; ++i) {
        const auto x = static_cast<float>(i % 1'000) + 1.0F;
        const auto z = static_cast<float>(i / 1'000) + 1.0F;
        changes.things.put.push_back(
            {.thing = {.id = ThingId{kFirstThing + static_cast<std::uint64_t>(number) * 1'000'000 +
                                     static_cast<std::uint64_t>(i)},
                       .pose = {.place = things::ThingPlace::at({x, 60.0F, z})},
                       .owner = owner},
             .city = id,
             .place = place});
    }
    return changes;
}

}  // namespace

Trial::Trial(const DatabaseAddress& address)
    : store_(address, [](const std::string& problem) {
          std::fprintf(stderr, "%s\n", problem.empty() ? "The database is back" : problem.c_str());
      }) {}

land::LandChanges Trial::load() {
    while (true) {
        if (auto all = store_.load(kServer)) {
            return std::move(*all);
        }
        std::this_thread::sleep_for(std::chrono::milliseconds{100});
    }
}

int Trial::storm(std::int64_t count) {
    std::signal(SIGTERM, [](int) { should_stop = 1; });
    const auto stored = load();
    Journal journal{store_, kServer};
    Office office{journal, stored, kServer, kNoLimits};
    auto next = static_cast<std::int64_t>(stored.people.people.put.size());
    const auto end = next + count;
    std::int64_t waiting = 0;
    double longest_tick = 0.0;
    while ((next < end && should_stop == 0) || waiting > 0) {
        const auto start = Clock::now();
        if (waiting < kMostWaiting && next < end && should_stop == 0) {
            DeviceKey device{};
            std::memcpy(device.data(), &next, sizeof(next));
            if (office.operate(now(), &land::OperatorCommands::admit,
                               land::Arrival{PersonKey{device}, device, "Trial"})) {
                ++waiting;
            }
            ++next;
        }
        for (const auto& settled : office.settle()) {
            --waiting;
            if (!settled.outcome) {
                std::fprintf(stderr, "Not stored\n");
                return 1;
            }
            if (!settled.outcome->people.identities.put.empty()) {
                const auto person = settled.outcome->people.identities.put.front().person;
                const auto number = static_cast<std::int64_t>(static_cast<std::uint64_t>(person) &
                                                              0xFFFF'FFFFU);
                const auto claimed = office.run(
                    person, now(), &land::AreaCommands::claim,
                    square(number), "Storm");
                waiting += claimed ? 1 : 0;
            }
            for (const auto& made : settled.outcome->land.cities.put) {
                std::printf("%llu\n", static_cast<unsigned long long>(made.id));
                const auto placed = office.run(made.founder, now(), &land::ThingCommands::place,
                                               made.place, things::ThingForm{},
                                               things::ThingPose{.place = kMiddle}, 1.0F);
                waiting += placed ? 1 : 0;
            }
            for (const auto& made : settled.outcome->things.put) {
                std::printf("%llu\n", static_cast<unsigned long long>(made.key()));
            }
        }
        std::fflush(stdout);
        longest_tick = std::max(longest_tick, milliseconds_since(start));
        std::this_thread::sleep_for(std::chrono::milliseconds{1});
    }
    std::fprintf(stderr, "The longest tick took %.2f ms\n", longest_tick);
    return 0;
}

int Trial::verify() {
    const auto stored = load();
    const land::LandLedger ledger{stored};
    const auto& books = ledger.stored();
    std::size_t promised = 0;
    unsigned long long id = 0;
    while (std::scanf("%llu", &id) == 1) {
        ++promised;
        if (books.things.things().find(ThingId{id}) != nullptr) {
            continue;
        }
        const auto* area = books.land.areas().find(AreaId{id});
        if (books.land.cities().find(AreaId{id}) == nullptr || area == nullptr) {
            std::printf("The city or thing %llu is gone\n", id);
            return 1;
        }
    }
    for (const auto& city : stored.land.cities.put) {
        const auto* area = books.land.areas().find(city.id);
        if (area == nullptr || area->tiles != land::TileSet::whole_city() ||
            books.access.of(city.id).grants.empty()) {
            std::printf("A city is only there in part\n");
            return 1;
        }
    }
    const auto kept = stored.land.cities.put.size() + stored.things.put.size();
    std::printf("All %zu cities and things that were promised are there, and %zu more\n", promised,
                kept - promised);
    return 0;
}

int Trial::measure(std::int64_t cities, std::int32_t parcels, std::int32_t things) {
    static_cast<void>(load());
    const auto filling = Clock::now();
    std::vector<double> times;
    for (std::int64_t i = 0; i < cities; ++i) {
        const auto changes = city(i, parcels, things);
        const auto start = Clock::now();
        if (store_.save(changes) != land::Saving::Saved) {
            return 1;
        }
        times.push_back(milliseconds_since(start));
    }
    const auto filled = milliseconds_since(filling);
    std::ranges::sort(times);
    std::printf("Stored %lld cities with %d parcels and %d things each in %.0f ms; one took %.2f "
                "ms, the slowest of a hundred %.2f ms\n",
                static_cast<long long>(cities), parcels, things, filled, times[times.size() / 2],
                times[times.size() * 99 / 100]);
    for (int i = 0; i < 3; ++i) {
        const auto start = Clock::now();
        const auto all = load();
        const auto read = milliseconds_since(start);
        const land::LandLedger ledger{all};
        std::printf("Loaded %zu cities, %zu areas and %zu things in %.0f ms, with building the "
                    "maps %.0f ms\n",
                    all.land.cities.put.size(), all.land.areas.put.size(), all.things.put.size(),
                    read, milliseconds_since(start));
    }
    return 0;
}

}  // namespace vw::storage
