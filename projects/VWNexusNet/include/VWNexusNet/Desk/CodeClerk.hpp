#pragma once

#include <VWNexusNet/Desk/CodeDesk.hpp>

#include <chrono>
#include <condition_variable>
#include <cstdint>
#include <deque>
#include <mutex>
#include <optional>
#include <string>
#include <thread>
#include <utility>
#include <vector>

namespace vw::nexus {

/// Fetches codes on a thread of its own, as the network may take long to give one.
/// When all places are taken, people wait here in the order they came.
class CodeClerk {
public:
    struct Question {
        std::uint64_t visit;
        std::string from;
        /// Nobody waits for the answer any longer.
        std::chrono::steady_clock::time_point ends_at;
    };

    /// `desk` must outlive this.
    explicit CodeClerk(CodeDesk& desk);

    void ask(Question question);
    /// The answers since the last call, each with its visit.
    [[nodiscard]] std::vector<std::pair<std::uint64_t, CodeDesk::Answer>> take_answers();

private:
    void work(const std::stop_token& stop);
    /// Nothing while the question has to wait.
    [[nodiscard]] std::optional<CodeDesk::Answer> answer(const Question& question);

    CodeDesk& desk_;
    std::mutex mutex_;
    std::condition_variable_any has_questions_;
    std::deque<Question> questions_;
    std::vector<std::pair<std::uint64_t, CodeDesk::Answer>> answers_;
    std::jthread thread_;
};

}  // namespace vw::nexus
