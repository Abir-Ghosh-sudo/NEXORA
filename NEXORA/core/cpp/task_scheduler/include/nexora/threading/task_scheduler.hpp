#pragma once

#include <condition_variable>
#include <cstddef>
#include <exception>
#include <functional>
#include <future>
#include <memory>
#include <limits>
#include <mutex>
#include <queue>
#include <stdexcept>
#include <stop_token>
#include <thread>
#include <tuple>
#include <type_traits>
#include <utility>
#include <vector>

namespace nexora::threading {

enum class TaskPriority {
    High = 0,
    Normal = 1,
    Low = 2
};

enum class ShutdownMode {
    Drain,
    CancelPending
};

/**
 * @brief Exception delivered to futures for tasks cancelled before execution.
 */
class TaskCancelled final : public std::runtime_error {
public:
    TaskCancelled() : std::runtime_error("NEXORA task was cancelled before execution") {}
};

/**
 * @brief Fixed-size, priority-aware worker pool.
 *
 * Tasks at the same priority execute in FIFO submission order. Higher
 * priorities are selected before lower priorities when a worker becomes free.
 * Strict priority ordering can starve low-priority work under sustained load.
 *
 * submit() is thread-safe. shutdown() is an owner-thread lifecycle operation
 * and must not be called from one of this scheduler's own worker tasks.
 */
class TaskScheduler final {
public:
    explicit TaskScheduler(
        std::size_t workerCount = std::thread::hardware_concurrency()
    ) {
        if (workerCount == 0) {
            workerCount = 1;
        }

        workers_.reserve(workerCount);
        try {
            for (std::size_t index = 0; index < workerCount; ++index) {
                workers_.emplace_back(
                    [this](std::stop_token) {
                        workerLoop();
                    }
                );
            }
        } catch (...) {
            {
                std::lock_guard<std::mutex> lock(mutex_);
                accepting_ = false;
            }
            condition_.notify_all();

            for (auto& worker : workers_) {
                if (worker.joinable()) {
                    worker.join();
                }
            }
            throw;
        }
    }

    TaskScheduler(const TaskScheduler&) = delete;
    TaskScheduler& operator=(const TaskScheduler&) = delete;
    TaskScheduler(TaskScheduler&&) = delete;
    TaskScheduler& operator=(TaskScheduler&&) = delete;

    ~TaskScheduler() {
        shutdown(ShutdownMode::Drain);
    }

    /**
     * @brief Submit work at the requested priority.
     *
     * Arguments are stored by value (use std::ref for intentional references).
     * The returned future receives either the callable's result or exception.
     * Submitting after shutdown begins throws std::runtime_error.
     */
    template <typename Function, typename... Args>
    auto submit(
        TaskPriority priority,
        Function&& function,
        Args&&... args
    ) -> std::future<std::invoke_result_t<
        std::decay_t<Function>,
        std::decay_t<Args>...
    >> {
        if (priority != TaskPriority::High &&
            priority != TaskPriority::Normal &&
            priority != TaskPriority::Low) {
            throw std::invalid_argument("NEXORA TaskScheduler received an invalid task priority");
        }

        using Result = std::invoke_result_t<
            std::decay_t<Function>,
            std::decay_t<Args>...
        >;

        auto promise = std::make_shared<std::promise<Result>>();
        auto future = promise->get_future();
        auto callable = std::make_shared<std::decay_t<Function>>(
            std::forward<Function>(function)
        );
        auto arguments = std::make_tuple(std::forward<Args>(args)...);

        Task task;
        task.priority = priority;
        task.execute = [
            promise,
            callable,
            arguments = std::move(arguments)
        ]() mutable {
            try {
                if constexpr (std::is_void_v<Result>) {
                    std::apply(
                        [&callable](auto&&... unpacked) {
                            std::invoke(
                                *callable,
                                std::forward<decltype(unpacked)>(unpacked)...
                            );
                        },
                        std::move(arguments)
                    );
                    promise->set_value();
                } else {
                    auto result = std::apply(
                        [&callable](auto&&... unpacked) -> Result {
                            return std::invoke(
                                *callable,
                                std::forward<decltype(unpacked)>(unpacked)...
                            );
                        },
                        std::move(arguments)
                    );
                    promise->set_value(std::move(result));
                }
            } catch (...) {
                promise->set_exception(std::current_exception());
            }
        };
        task.cancel = [promise]() {
            try {
                throw TaskCancelled{};
            } catch (...) {
                promise->set_exception(std::current_exception());
            }
        };

        {
            std::lock_guard<std::mutex> lock(mutex_);
            if (!accepting_) {
                throw std::runtime_error(
                    "NEXORA TaskScheduler is not accepting new tasks"
                );
            }

            // Never wrap the FIFO tie-breaker: after exhaustion, reject new
            // submissions rather than allowing older tasks to sort after newer ones.
            if (nextSequence_ == std::numeric_limits<std::size_t>::max()) {
                throw std::overflow_error("NEXORA TaskScheduler task sequence exhausted");
            }

            task.sequence = nextSequence_++;
            tasks_.push(std::move(task));
        }

        condition_.notify_one();
        return future;
    }

    /**
     * @brief Submit work at normal priority.
     */
    template <typename Function, typename... Args>
    auto submit(Function&& function, Args&&... args) {
        return submit(
            TaskPriority::Normal,
            std::forward<Function>(function),
            std::forward<Args>(args)...
        );
    }

    /**
     * @brief Stop accepting tasks and finish the worker pool.
     *
     * Drain executes all queued tasks before workers exit. CancelPending
     * completes queued task futures with TaskCancelled; already-running tasks
     * are allowed to finish. Repeated calls after shutdown are harmless.
     */
    void shutdown(ShutdownMode mode = ShutdownMode::Drain) {
        if (activeScheduler_ == this) {
            throw std::logic_error(
                "TaskScheduler::shutdown cannot be called from a worker task"
            );
        }

        // Only one caller may transition shutdown or join the worker set.
        // Check worker context before taking this lock: a worker must never
        // block behind an external shutdown that is waiting to join it.
        // The lifecycle lock covers the state transition and every worker join.
        // A second caller waits here and observes an already-joined worker set.
        std::lock_guard<std::mutex> shutdownLock(shutdownMutex_);

        std::vector<std::function<void()>> cancellations;
        {
            std::lock_guard<std::mutex> lock(mutex_);
            if (accepting_) {
                accepting_ = false;

                if (mode == ShutdownMode::CancelPending) {
                    cancellations.reserve(tasks_.size());
                    while (!tasks_.empty()) {
                        cancellations.push_back(tasks_.top().cancel);
                        tasks_.pop();
                    }
                }
            }
        }

        for (auto& cancel : cancellations) {
            cancel();
        }

        condition_.notify_all();

        for (auto& worker : workers_) {
            if (worker.joinable()) {
                worker.join();
            }
        }
    }

    [[nodiscard]] std::size_t workerCount() const noexcept {
        return workers_.size();
    }

    [[nodiscard]] std::size_t pendingTaskCount() const {
        std::lock_guard<std::mutex> lock(mutex_);
        return tasks_.size();
    }

    [[nodiscard]] bool isAccepting() const {
        std::lock_guard<std::mutex> lock(mutex_);
        return accepting_;
    }

private:
    struct Task {
        TaskPriority priority{TaskPriority::Normal};
        std::size_t sequence{0};
        std::function<void()> execute;
        std::function<void()> cancel;
    };

    struct TaskOrder {
        bool operator()(const Task& left, const Task& right) const noexcept {
            if (left.priority != right.priority) {
                return static_cast<int>(left.priority) >
                       static_cast<int>(right.priority);
            }
            return left.sequence > right.sequence;
        }
    };

    [[nodiscard]] bool isWorkerThread() const noexcept {
        const auto current = std::this_thread::get_id();
        for (const auto& worker : workers_) {
            if (worker.joinable() && worker.get_id() == current) {
                return true;
            }
        }
        return false;
    }

    void workerLoop() {
        struct ActiveSchedulerGuard final {
            explicit ActiveSchedulerGuard(TaskScheduler* scheduler) noexcept
                : previous(activeScheduler_) {
                activeScheduler_ = scheduler;
            }
            ~ActiveSchedulerGuard() {
                activeScheduler_ = previous;
            }
            TaskScheduler* previous;
        } activeGuard(this);

        while (true) {
            Task task;
            {
                std::unique_lock<std::mutex> lock(mutex_);
                condition_.wait(lock, [this] {
                    return !tasks_.empty() || !accepting_;
                });

                if (tasks_.empty() && !accepting_) {
                    return;
                }

                task = tasks_.top();
                tasks_.pop();
            }

            task.execute();
        }
    }

    mutable std::mutex mutex_;
    std::mutex shutdownMutex_;
    std::condition_variable condition_;
    std::priority_queue<Task, std::vector<Task>, TaskOrder> tasks_;
    std::vector<std::jthread> workers_;
    std::size_t nextSequence_{0};
    bool accepting_{true};

    inline static thread_local TaskScheduler* activeScheduler_{nullptr};
};

} // namespace nexora::threading
