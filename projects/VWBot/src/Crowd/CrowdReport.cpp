#include <VWBot/Crowd/CrowdReport.hpp>

#include <algorithm>
#include <cstdio>

namespace vw::bot {
namespace {

/// Nothing where nothing is built.
void tell_arrivals(const std::vector<BotReport>& reports) {
    std::vector<ThingArrival> arrivals;
    for (const auto& report : reports) {
        if (report.things.most() > 0) {
            arrivals.push_back(report.things);
        }
    }
    if (arrivals.empty()) {
        return;
    }
    std::ranges::sort(arrivals, {}, &ThingArrival::seconds);
    const auto& middle = arrivals[arrivals.size() / 2];
    std::printf("Things: %zu bots knew up to %zu after %.2f s in the middle and %.2f s at the latest, "
                "with %.0f kB received by then\n",
                arrivals.size(), middle.most(), middle.seconds(), arrivals.back().seconds(),
                static_cast<double>(middle.bytes()) / 1000.0);
}

}  // namespace

bool CrowdReport::print(const std::vector<BotReport>& reports, std::size_t others_expected) {
    std::size_t content = 0;
    for (const auto& report : reports) {
        const auto problem = report.problem(others_expected);
        content += problem ? 0 : 1;
        const auto seconds = std::max(report.seconds_in_world, 0.001);
        std::printf("%-8s %-4s %5.1f s  %6.1f updates/s  %3zu others seen, %4.1f ticks old  "
                    "%5.1f kB/s  %3zu land  sky %.2f m off  "
                    "%u corrections%s%s\n",
                    report.name.c_str(), problem ? "FAIL" : "ok", report.seconds_in_world,
                    static_cast<double>(report.updates) / seconds, report.most_others_seen,
                    report.average_age_ticks,
                    static_cast<double>(report.received_bytes) / seconds / 1000.0,
                    report.land.chunks, report.sky_metres_apart, report.corrections,
                    problem ? "  - " : "", problem ? problem->c_str() : "");
    }
    tell_arrivals(reports);
    std::printf("%zu of %zu bots ok\n", content, reports.size());
    return content == reports.size();
}

}  // namespace vw::bot
