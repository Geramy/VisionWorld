#pragma once

#include <VWPhysics/Stages/Seat.hpp>
#include <VWPhysics/Stages/Share.hpp>
#include <VWPhysics/Stages/StageId.hpp>

#include <concepts>
#include <cstddef>
#include <cstdint>

namespace vw::physics {

/// The processor has the complete C++ version of every stage. All graphics chips share one
/// version written in Loom: the M5 and the two AMD ones.
enum class BackEndId : std::uint8_t { Processor, LoomApple10, LoomGfx1151, LoomGfx1201 };
inline constexpr std::size_t kBackEnds = 4;

/// The flat arrays that one stage reads and writes, without pointers in the data. They
/// belong to the world: a back end keeps nothing that it could not work out again.
template <typename T>
concept StageJob = requires(const T& job) {
    { T::kStage } -> std::convertible_to<StageId>;
    { T::kAgreement } -> std::convertible_to<Agreement>;
    { job.units() } -> std::convertible_to<std::size_t>;
};

/// A job that cannot be cut, but that a team of threads can do together.
template <typename T>
concept TeamJob = StageJob<T> && requires(const T& job, const Seat& seat) { job.work(seat); };

/// CRTP base of what can run stages. Derived provides:
///   static constexpr BackEndId kId;
///   static constexpr bool gives_same_bytes(StageId stage);   // shown by a test for each one
///   void do_start(const SomeJob& job, const Share& share);   // both for each stage that it
///   bool do_finish(const SomeJob& job, const Share& share);  // can run
/// do_start only sets the work going. do_finish waits for it and then writes the results of
/// this share and of no other. It returns false when the work failed or is late and writes
/// nothing: the processor does the share then, and nobody sees more than a slower frame.
///
/// What is late may still be writing while the processor does its share again, and even in
/// the next step. So the work of a back end reads copies that were made in do_start and
/// writes into buffers of its own. Those stay as they are until that work has really ended,
/// and only do_finish copies from them into the job.
template <typename Derived>
class IBackEnd {
public:
    [[nodiscard]] static constexpr BackEndId id() { return Derived::kId; }

    template <StageJob Job>
    static constexpr bool kRuns =
        (Job::kAgreement == Agreement::LooksOnly || Derived::gives_same_bytes(Job::kStage)) &&
        requires(Derived& back_end, const Job& job, const Share& share) {
            back_end.do_start(job, share);
            { back_end.do_finish(job, share) } -> std::same_as<bool>;
        };

    template <StageJob Job>
        requires kRuns<Job>
    void start(const Job& job, const Share& share) {
        static_cast<Derived&>(*this).do_start(job, share);
    }
    template <StageJob Job>
        requires kRuns<Job>
    [[nodiscard]] bool finish(const Job& job, const Share& share) {
        return static_cast<Derived&>(*this).do_finish(job, share);
    }

protected:
    IBackEnd() = default;
    ~IBackEnd() = default;
    IBackEnd(const IBackEnd&) = default;
    IBackEnd& operator=(const IBackEnd&) = default;
    IBackEnd(IBackEnd&&) = default;
    IBackEnd& operator=(IBackEnd&&) = default;
};

template <typename T>
concept BackEndPart = std::derived_from<T, IBackEnd<T>> && requires {
    { T::id() } -> std::same_as<BackEndId>;
};

}  // namespace vw::physics
