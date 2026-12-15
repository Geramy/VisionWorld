#include <VWServer/Scripting/ScriptAiWorker.hpp>

#include <utility>

namespace vw::server {

ScriptAiWorker::ScriptAiWorker(ScriptAiConfig config, ScriptAiPostFn post)
    : config_(std::move(config)),
      agent_(config_, std::move(post)),
      thread_([this] { worker_loop(); }) {}

ScriptAiWorker::~ScriptAiWorker() {
    {
        std::lock_guard lock(mu_);
        stopping_ = true;
    }
    cv_.notify_all();
    if (thread_.joinable()) { thread_.join(); }
}

bool ScriptAiWorker::allow_rate_locked(PersonId person, std::chrono::steady_clock::time_point now) {
    auto& hits = hourly_hits_[person];
    const auto cutoff = now - std::chrono::hours{1};
    while (!hits.empty() && hits.front() < cutoff) { hits.pop_front(); }
    if (hits.size() >= config_.max_requests_per_hour) { return false; }
    hits.push_back(now);
    return true;
}

ScriptAiWorker::EnqueueStatus ScriptAiWorker::enqueue(Job job) {
    {
        std::lock_guard lock(mu_);
        if (active_peers_.contains(job.peer)) { return EnqueueStatus::AlreadyBusy; }
        if (pending_.size() >= kMaxPendingJobs) { return EnqueueStatus::QueueFull; }
        if (!allow_rate_locked(job.person, std::chrono::steady_clock::now())) {
            return EnqueueStatus::RateLimited;
        }
        active_peers_.insert(job.peer);
        pending_.push_back(std::move(job));
    }
    cv_.notify_one();
    return EnqueueStatus::Accepted;
}

std::vector<ScriptAiWorker::Completed> ScriptAiWorker::drain_completed() {
    std::lock_guard lock(mu_);
    std::vector<Completed> out;
    out.swap(completed_);
    return out;
}

void ScriptAiWorker::cancel_peer(PeerId peer) {
    std::lock_guard lock(mu_);
    for (auto it = pending_.begin(); it != pending_.end();) {
        if (it->peer == peer) {
            it = pending_.erase(it);
            active_peers_.erase(peer);
        } else {
            ++it;
        }
    }
}

void ScriptAiWorker::worker_loop() {
    while (true) {
        Job job;
        {
            std::unique_lock lock(mu_);
            cv_.wait(lock, [this] { return stopping_ || !pending_.empty(); });
            if (stopping_) { return; }
            job = std::move(pending_.front());
            pending_.pop_front();
        }

        auto reply = agent_.run(std::move(job.request));

        {
            std::lock_guard lock(mu_);
            active_peers_.erase(job.peer);
            completed_.push_back({job.peer, job.request_id, job.thing, std::move(reply)});
        }
    }
}

}  // namespace vw::server
