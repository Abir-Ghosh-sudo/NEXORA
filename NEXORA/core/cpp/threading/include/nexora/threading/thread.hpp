#pragma once

#include <exception>
#include <functional>
#include <mutex>
#include <stop_token>
#include <thread>
#include <tuple>
#include <type_traits>
#include <utility>

namespace nexora::threading {

/**
 * @brief RAII-managed C++20 worker thread.
 *
 * Thread starts only when start() is called. A running worker receives a
 * std::stop_token when its callable accepts one. Destruction requests stop
 * and joins through std::jthread's RAII behavior.
 *
 * The object is not internally synchronized for concurrent start()/join()
 * calls. Coordinate lifecycle operations from one owning thread.
 */
class Thread final {
public:
    Thread() = default;

    Thread(const Thread&) = delete;
    Thread& operator=(const Thread&) = delete;
    Thread(Thread&&) = delete;
    Thread& operator=(Thread&&) = delete;

    ~Thread() = default;

    /**
     * @brief Start a worker.
     * @return false if this object already owns a joinable worker.
     *
     * The callable may accept either (std::stop_token, Args...) or (Args...).
     * Worker exceptions are captured and can be rethrown with
     * rethrowIfFailed() after the worker has completed.
     */
    template <typename Function, typename... Args>
    [[nodiscard]] bool start(Function&& function, Args&&... args) {
        if (worker_.joinable()) {
            return false;
        }

        {
            std::lock_guard<std::mutex> lock(exceptionMutex_);
            failure_ = nullptr;
        }

        using Callable = std::decay_t<Function>;
        auto task = [
            this,
            callable = Callable(std::forward<Function>(function)),
            arguments = std::make_tuple(std::forward<Args>(args)...)
        ](std::stop_token token) mutable noexcept {
            try {
                std::apply(
                    [&callable, token](auto&&... unpacked) {
                        if constexpr (std::is_invocable_v<
                                          Callable&,
                                          std::stop_token,
                                          decltype(unpacked)...>) {
                            std::invoke(
                                callable,
                                token,
                                std::forward<decltype(unpacked)>(unpacked)...
                            );
                        } else {
                            static_assert(
                                std::is_invocable_v<
                                    Callable&,
                                    decltype(unpacked)...
                                >,
                                "Thread callable must accept its arguments, "
                                "optionally preceded by std::stop_token."
                            );
                            std::invoke(
                                callable,
                                std::forward<decltype(unpacked)>(unpacked)...
                            );
                        }
                    },
                    std::move(arguments)
                );
            } catch (...) {
                std::lock_guard<std::mutex> lock(exceptionMutex_);
                failure_ = std::current_exception();
            }
        };

        worker_ = std::jthread(std::move(task));
        return true;
    }

    /**
     * @brief Request cooperative cancellation.
     * @return true only when this call makes the first stop request.
     */
    [[nodiscard]] bool requestStop() noexcept {
        return worker_.joinable() && worker_.request_stop();
    }

    /**
     * @brief Join the worker if one is joinable.
     * @return true when a join was performed; false when already joined.
     */
    [[nodiscard]] bool join() {
        if (!worker_.joinable()) {
            return false;
        }

        worker_.join();
        return true;
    }

    [[nodiscard]] bool joinable() const noexcept {
        return worker_.joinable();
    }

    [[nodiscard]] std::thread::id getId() const noexcept {
        return worker_.get_id();
    }

    [[nodiscard]] std::stop_token getStopToken() const noexcept {
        return worker_.get_stop_token();
    }

    /**
     * @brief Rethrow an exception captured from the worker, if any.
     */
    void rethrowIfFailed() const {
        std::exception_ptr failure;
        {
            std::lock_guard<std::mutex> lock(exceptionMutex_);
            failure = failure_;
        }

        if (failure) {
            std::rethrow_exception(failure);
        }
    }

private:
    std::jthread worker_;
    mutable std::mutex exceptionMutex_;
    std::exception_ptr failure_;
};

} // namespace nexora::threading
