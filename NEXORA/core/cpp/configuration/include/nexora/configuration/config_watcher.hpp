
#pragma once

#include <atomic>
#include <chrono>
#include <condition_variable>
#include <filesystem>
#include <functional>
#include <mutex>
#include <thread>
#include <utility>

namespace nexora::configuration
{

class ConfigWatcher
{
public:
    using Callback = std::function<void()>;
    using Duration = std::chrono::milliseconds;

    explicit ConfigWatcher(
        std::filesystem::path filePath,
        Duration interval = Duration{500}
    )
        : filePath_(std::move(filePath)),
          interval_(interval.count() > 0
              ? interval
              : Duration{500})
    {
    }

    ConfigWatcher(const ConfigWatcher&) = delete;
    ConfigWatcher& operator=(const ConfigWatcher&) = delete;

    ConfigWatcher(ConfigWatcher&&) = delete;
    ConfigWatcher& operator=(ConfigWatcher&&) = delete;

    ~ConfigWatcher()
    {
        stop();
    }

    void setCallback(Callback callback)
    {
        std::lock_guard<std::mutex> lock(mutex_);
        callback_ = std::move(callback);
    }

    [[nodiscard]]
    bool start()
    {
        std::lock_guard<std::mutex> lifecycleLock(lifecycleMutex_);

        if (joining_ || running_.load() || worker_.joinable())
        {
            return false;
        }

        std::error_code error;

        {
            std::lock_guard<std::mutex> lock(mutex_);
            lastWriteTime_ =
                std::filesystem::last_write_time(filePath_, error);
        }

        if (error)
        {
            return false;
        }

        stopRequested_.store(false);
        running_.store(true);

        try
        {
            worker_ = std::thread(
                &ConfigWatcher::watchLoop,
                this
            );
            workerId_ = worker_.get_id();
        }
        catch (...)
        {
            running_.store(false);
            stopRequested_.store(true);
            workerId_ = std::thread::id{};
            return false;
        }

        return true;
    }

    void stop()
    {
        stopRequested_.store(true);
        condition_.notify_all();

        std::unique_lock<std::mutex> lifecycleLock(lifecycleMutex_);

        // A callback may request its own shutdown. Never join the current
        // worker, including while another thread is already joining it.
        if (workerId_ == std::this_thread::get_id())
        {
            return;
        }

        if (joining_)
        {
            lifecycleCondition_.wait(
                lifecycleLock,
                [this]() { return !joining_; }
            );
            return;
        }

        if (!worker_.joinable())
        {
            running_.store(false);
            return;
        }

        joining_ = true;
        lifecycleLock.unlock();
        worker_.join();
        lifecycleLock.lock();
        workerId_ = std::thread::id{};
        joining_ = false;
        running_.store(false);
        lifecycleCondition_.notify_all();
    }

    [[nodiscard]]
    bool isRunning() const noexcept
    {
        return running_.load();
    }

    [[nodiscard]]
    const std::filesystem::path& filePath() const noexcept
    {
        return filePath_;
    }

private:
    void watchLoop()
    {
        while (!stopRequested_.load())
        {
            {
                std::unique_lock<std::mutex> lock(waitMutex_);

                condition_.wait_for(
                    lock,
                    interval_,
                    [this]()
                    {
                        return stopRequested_.load();
                    }
                );
            }

            if (stopRequested_.load())
            {
                break;
            }

            std::error_code error;

            const auto currentWriteTime =
                std::filesystem::last_write_time(filePath_, error);

            if (error)
            {
                continue;
            }

            bool changed = false;

            {
                std::lock_guard<std::mutex> lock(mutex_);

                if (currentWriteTime != lastWriteTime_)
                {
                    lastWriteTime_ = currentWriteTime;
                    changed = true;
                }
            }

            if (changed)
            {
                Callback callback;

                {
                    std::lock_guard<std::mutex> lock(mutex_);
                    callback = callback_;
                }

                if (callback)
                {
                    try
                    {
                        callback();
                    }
                    catch (...)
                    {
                        // Prevent callback exceptions from terminating
                        // the watcher thread.
                    }
                }
            }
        }

        running_.store(false);
    }

private:
    std::filesystem::path filePath_;
    Duration interval_;

    std::atomic<bool> running_{false};
    std::atomic<bool> stopRequested_{true};

    // Serializes start/stop and protects worker_ while it is joined.
    std::mutex lifecycleMutex_;
    std::condition_variable lifecycleCondition_;
    std::thread::id workerId_{};
    bool joining_{false};

    std::mutex mutex_;
    std::mutex waitMutex_;
    std::condition_variable condition_;

    std::thread worker_;

    std::filesystem::file_time_type lastWriteTime_{};
    Callback callback_;
};

} // namespace nexora::configuration
