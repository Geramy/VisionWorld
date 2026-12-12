#include <VWNexusNet/Desk/CodeClerk.hpp>

namespace vw::nexus {

CodeClerk::CodeClerk(CodeDesk& desk)
    : desk_(desk), thread_([this](const std::stop_token& stop) { work(stop); }) {}

void CodeClerk::ask(Question question) {
    const std::scoped_lock lock{mutex_};
    questions_.push_back(std::move(question));
    has_questions_.notify_one();
}

std::vector<std::pair<std::uint64_t, CodeDesk::Answer>> CodeClerk::take_answers() {
    const std::scoped_lock lock{mutex_};
    return std::exchange(answers_, {});
}

void CodeClerk::work(const std::stop_token& stop) {
    std::unique_lock lock{mutex_};
    while (has_questions_.wait(lock, stop, [this] { return !questions_.empty(); })) {
        if (stop.stop_requested()) {
            return;
        }
        const auto question = std::move(questions_.front());
        questions_.pop_front();
        if (std::chrono::steady_clock::now() >= question.ends_at) {
            continue;
        }
        lock.unlock();
        auto answer = desk_.ask(question.from);
        lock.lock();
        answers_.emplace_back(question.visit, std::move(answer));
    }
}

}  // namespace vw::nexus
