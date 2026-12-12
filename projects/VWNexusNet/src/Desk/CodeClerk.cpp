#include <VWNexusNet/Desk/CodeClerk.hpp>

#include <iterator>

namespace vw::nexus {
namespace {

/// How often those who wait are looked at again.
constexpr std::chrono::milliseconds kPause{100};
/// An answer has to reach the other side before the visit ends.
constexpr std::chrono::milliseconds kTimeToAnswer{1'000};

}  // namespace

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
    std::deque<Question> queue;
    std::unique_lock lock{mutex_};
    while (!stop.stop_requested()) {
        const auto has_more = [this] { return !questions_.empty(); };
        if (queue.empty()) {
            has_questions_.wait(lock, stop, has_more);
        } else {
            has_questions_.wait_for(lock, stop, kPause, has_more);
        }
        queue.insert(queue.end(), std::make_move_iterator(questions_.begin()),
                     std::make_move_iterator(questions_.end()));
        questions_.clear();

        for (auto question = queue.begin(); question != queue.end() && !stop.stop_requested();) {
            lock.unlock();
            auto answered = answer(*question);
            lock.lock();
            if (answered) {
                answers_.emplace_back(question->visit, *std::move(answered));
            }
            question = answered ? queue.erase(question) : std::next(question);
        }
    }
}

std::optional<CodeDesk::Answer> CodeClerk::answer(const Question& question) {
    const auto now = std::chrono::steady_clock::now();
    return now >= question.ends_at - kTimeToAnswer ? CodeDesk::come_back_soon()
                                                   : desk_.ask(question.from, now);
}

}  // namespace vw::nexus
