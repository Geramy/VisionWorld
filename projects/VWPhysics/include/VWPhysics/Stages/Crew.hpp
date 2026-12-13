#pragma once

#include <VWPhysics/Backends/SpareThreads.hpp>
#include <VWPhysics/Stages/IBackEnd.hpp>
#include <VWPhysics/Stages/StagePlan.hpp>

#include <algorithm>
#include <array>
#include <chrono>
#include <cstddef>
#include <tuple>
#include <utility>

namespace vw::physics {

/// All back ends of a world. The first one is the processor, which can do everything.
template <BackEndPart Processor, BackEndPart... Others>
class Crew {
    static_assert(Processor::id() == BackEndId::Processor, "the processor comes first");

public:
    Crew() = default;
    explicit Crew(Processor processor, Others... others)
        : members_(std::move(processor), std::move(others)...) {
        (lend_threads(std::get<Others>(members_)), ...);
    }

    /// Runs a stage, cut as the plan says. The processor does its own share while the
    /// others work, and then whatever they did not manage.
    template <StageJob Job>
    void run(const Job& job, StagePlan& plan) {
        const auto began = Clock::now();
        const auto units = job.units();
        std::size_t next = 0;
        [[maybe_unused]] std::array<Share, sizeof...(Others) + 1> shares{};
        [[maybe_unused]] std::size_t helper = 0;
        ((shares[++helper] = start<Others>(job, plan, units, next)), ...);
        alone(job, {next, units});
        helper = 0;
        (finish<Others>(job, shares[++helper]), ...);
        milliseconds_[static_cast<std::size_t>(Job::kStage)] +=
            std::chrono::duration<double, std::milli>(Clock::now() - began).count();
    }

    template <typename Member>
    [[nodiscard]] Member& member() { return std::get<Member>(members_); }

    /// For work between the stages.
    [[nodiscard]] SpareThreads spare_threads() const {
        return std::get<Processor>(members_).spare_threads();
    }

    /// How long each stage has taken since the last call.
    [[nodiscard]] std::array<double, kStages> take_times() {
        return std::exchange(milliseconds_, {});
    }

private:
    using Clock = std::chrono::steady_clock;

    template <typename Member, typename Job>
    [[nodiscard]] Share start(const Job& job, StagePlan& plan, std::size_t units,
                              std::size_t& next) {
        if constexpr (Member::template kRuns<Job>) {
            const auto wanted = plan.units_for(Job::kStage, Member::id(), units);
            const Share share{next, next + std::min(wanted, units - next)};
            if (share.size() > 0) {
                std::get<Member>(members_).start(job, share);
            }
            next = share.last;
            return share;
        }
        return {};
    }

    template <typename Member, typename Job>
    void finish(const Job& job, const Share& share) {
        if constexpr (Member::template kRuns<Job>) {
            if (share.size() > 0 && !std::get<Member>(members_).finish(job, share)) {
                alone(job, share);
            }
        }
    }

    template <typename Member>
    void lend_threads(Member& member) {
        const auto threads = spare_threads();
        if constexpr (requires { member.take_threads(threads); }) {
            member.take_threads(threads);
        }
    }

    template <typename Job>
    void alone(const Job& job, const Share& share) {
        static_assert(Processor::template kRuns<Job>, "the processor must do every stage");
        auto& processor = std::get<Processor>(members_);
        processor.start(job, share);
        static_cast<void>(processor.finish(job, share));
    }

    std::tuple<Processor, Others...> members_;
    std::array<double, kStages> milliseconds_{};
};

}  // namespace vw::physics
