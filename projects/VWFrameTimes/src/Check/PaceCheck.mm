#include <VWFrameTimes/Check/PaceCheck.hpp>

#include <VWClient/Performance/ChipTimer.hpp>
#include <VWClientCore/Timing/FrameTally.hpp>
#include <VWClientCore/Timing/HeadsetPace.hpp>

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdio>
#include <fstream>
#include <limits>
#include <vector>

namespace vw::frame_times {
namespace {

using client::HeadsetPace;

constexpr int kPicturesInARow = 4;
constexpr int kFewestRounds = 16;
constexpr int kMostRounds = 80;
/// Two runs of the same build differ by up to a tenth.
constexpr double kTolerance = 0.15;

/// How long one view takes compared with the measured picture.
struct Shares {
    std::vector<double> all;

    [[nodiscard]] double middle() const { return client::FrameTally::percentile(all, 0.5); }
    /// The true middle lies between these in 95 of 100 cases, however the values are spread.
    [[nodiscard]] double lowest() const { return client::FrameTally::percentile(all, 0.5 - margin()); }
    [[nodiscard]] double highest() const { return client::FrameTally::percentile(all, 0.5 + margin()); }

private:
    [[nodiscard]] double margin() const { return 0.98 / std::sqrt(static_cast<double>(all.size())); }
};

enum class Answer { Yes, No, Unclear };

/// Whether a view takes longer than `share` of the measured picture.
Answer is_above(const Shares& shares, double share) {
    if (shares.lowest() > share) {
        return Answer::Yes;
    }
    return shares.highest() <= share ? Answer::No : Answer::Unclear;
}

std::string name_of(const client::RouteStop& stop) {
    std::string name{stop.name};
    std::ranges::replace(name, ' ', '_');
    return name;
}

}  // namespace

PaceCheck::PaceCheck(id<MTLDevice> device, id<MTLLibrary> library, id<MTLLibrary> measured, NSURL* resources,
                     client::RoutePicture::Size size)
    : queue_([device newCommandQueue]),
      picture_(device, library, resources, size),
      measured_(device, measured, resources, size) {}

PaceCheck::Reference PaceCheck::read(const std::string& file) {
    Reference reference;
    std::ifstream in{file};
    std::string name;
    double share = 0.0;
    while (in >> name >> share) {
        reference[name] = share;
    }
    return reference;
}

double PaceCheck::time(const client::RouteStop& stop) {
    return client::chip_ms(queue_, kPicturesInARow, [&](id<MTLCommandBuffer> commands) {
        picture_.encode(commands, stop, client::FrameParts::all());
    });
}

double PaceCheck::time_measured() const {
    return client::chip_ms(queue_, kPicturesInARow,
                           [&](id<MTLCommandBuffer> commands) { measured_.encode(commands); });
}

PaceCheck::Verdict PaceCheck::run(const Reference& reference) {
    struct View {
        const client::RouteStop& stop;
        std::string name;
        double known;
        Shares shares;

        [[nodiscard]] HeadsetPace::Limits limits() const { return HeadsetPace::limits(stop.people); }
        [[nodiscard]] Answer is_too_slow() const {
            return is_above(shares, HeadsetPace::share(limits().too_slow_ms));
        }
        [[nodiscard]] Answer is_slower() const { return is_above(shares, known * (1.0 + kTolerance)); }
        [[nodiscard]] bool is_clear() const {
            return is_too_slow() != Answer::Unclear && is_slower() != Answer::Unclear;
        }
    };
    std::vector<View> views;
    for (const auto& stop : client::kRoute) {
        const auto name = name_of(stop);
        const auto known = reference.find(name);
        views.push_back({stop, name, known == reference.end() ? std::numeric_limits<double>::infinity() : known->second, {}});
    }

    auto before = time_measured();
    // The first round only warms the chip up.
    for (int round = 0; round <= kMostRounds; ++round) {
        for (auto& view : views) {
            const auto picture = time(view.stop);
            const auto after = time_measured();
            if (round > 0) {
                view.shares.all.push_back(2.0 * picture / (before + after));
            }
            before = after;
        }
        if (round >= kFewestRounds && std::ranges::all_of(views, &View::is_clear)) {
            break;
        }
    }

    auto verdict = Verdict::Good;
    std::printf("The times on an M5 are calculated from one old measurement on a headset, not measured.\n");
    std::printf("%-12s %7s %15s %7s  %s\n", "view", "share", "surely between", "known", "on an M5 at most");
    for (const auto& view : views) {
        const auto expected = HeadsetPace::expected_ms(view.shares.middle());
        const char* remark = expected > view.limits().aim_ms ? "above our aim" : "";
        if (view.is_too_slow() == Answer::Yes) {
            remark = "TOO SLOW for a headset";
            verdict = Verdict::TooSlow;
        } else if (view.is_slower() == Answer::Yes) {
            remark = "SLOWER than before";
            verdict = Verdict::TooSlow;
        } else if (!view.is_clear()) {
            remark = "unclear, the Mac is too busy";
            verdict = verdict == Verdict::Good ? Verdict::MacTooBusy : verdict;
        }
        std::printf("%-12s %7.3f %7.3f %7.3f %7.3f  %5.1f ms  %s\n", view.name.c_str(), view.shares.middle(),
                    view.shares.lowest(), view.shares.highest(), view.known, expected, remark);
    }
    std::printf("%zu rounds\n", views.front().shares.all.size());
    return verdict;
}

}  // namespace vw::frame_times
