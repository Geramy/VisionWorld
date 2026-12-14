#pragma once

#include <VWServer/Scripting/ScriptAiAgent.hpp>
#include <VWShared/Core/Ids.hpp>

#include <chrono>
#include <condition_variable>
#include <cstddef>
#include <cstdint>
#include <deque>
#include <mutex>
#include <string>
#include <thread>
#include <unordered_map>
#include <unordered_set>
#include <vector>

namespace vw::server {

/// Runs AI script-helper jobs off the 30 Hz world tick on one bounded background thread, enforcing
/// max 1 in-flight request per player and an hourly per-player allowance.
class ScriptAiWorker {
public:
    static constexpr std::size_t kMaxPendingJobs = 16;

    struct Job {
        PeerId peer{};
        PersonId person{};
        std::uint32_t request_id = 0;
        ThingId thing{};
        ScriptAiAgent::Request request;
    };

    struct Completed {
        PeerId peer{};
        std::uint32_t request_id = 0;
        ThingId thing{};
        ScriptAiAgent::Reply reply;
    };

    enum class EnqueueStatus : std::uint8_t { Accepted, AlreadyBusy, RateLimited, QueueFull };

    explicit ScriptAiWorker(ScriptAiConfig config = ScriptAiConfig::from_environment(),
                            ScriptAiPostFn post = ScriptAiTransport::post_json);
    ~ScriptAiWorker();

    ScriptAiWorker(const ScriptAiWorker&) = delete;
    ScriptAiWorker& operator=(const ScriptAiWorker&) = delete;

    [[nodiscard]] EnqueueStatus enqueue(Job job);
    [[nodiscard]] std::vector<Completed> drain_completed();
    void cancel_peer(PeerId peer);

private:
    void worker_loop();
    bool allow_rate_locked(PersonId person, std::chrono::steady_clock::time_point now);

    ScriptAiConfig config_;
    ScriptAiAgent agent_;
    std::mutex mu_;
    std::condition_variable cv_;
    std::deque<Job> pending_;
    std::vector<Completed> completed_;
    std::unordered_set<PeerId> active_peers_;
    std::unordered_map<PersonId, std::deque<std::chrono::steady_clock::time_point>> hourly_hits_;
    bool stopping_ = false;
    std::thread thread_;
};

}  // namespace vw::server
