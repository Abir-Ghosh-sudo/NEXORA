#pragma once
#include <algorithm>
#include <atomic>
#include <cstddef>
#include <cstdint>
#include <functional>
#include <mutex>
#include <typeindex>
#include <type_traits>
#include <unordered_map>
#include <utility>
#include <vector>

namespace nexora::events {

class EventBus final {
public:
    using SubscriptionId = std::uint64_t;

    EventBus() = default;
    EventBus(const EventBus&) = delete;
    EventBus& operator=(const EventBus&) = delete;
    EventBus(EventBus&&) = delete;
    EventBus& operator=(EventBus&&) = delete;

    template <typename EventT, typename Handler>
    [[nodiscard]] SubscriptionId subscribe(Handler&& handler) {
        static_assert(!std::is_reference_v<EventT>, "Event type must not be a reference.");
        static_assert(!std::is_void_v<EventT>, "Event type must not be void.");

        std::function<void(const EventT&)> typedHandler(std::forward<Handler>(handler));
        if (!typedHandler) return 0;

        const SubscriptionId id = nextId_.fetch_add(1, std::memory_order_relaxed);
        if (id == 0) return 0;

        Callback erasedHandler = [callback = std::move(typedHandler)](const void* payload) {
            callback(*static_cast<const EventT*>(payload));
        };

        {
            std::lock_guard<std::mutex> lock(mutex_);
            subscribers_[std::type_index(typeid(EventT))].push_back(
                Subscriber{id, std::move(erasedHandler)}
            );
        }
        return id;
    }

    [[nodiscard]] bool unsubscribe(SubscriptionId id) {
        if (id == 0) return false;
        std::lock_guard<std::mutex> lock(mutex_);

        for (auto it = subscribers_.begin(); it != subscribers_.end();) {
            auto& handlers = it->second;
            const auto oldSize = handlers.size();
            handlers.erase(
                std::remove_if(handlers.begin(), handlers.end(),
                    [id](const Subscriber& item) { return item.id == id; }),
                handlers.end()
            );
            if (handlers.size() != oldSize) {
                if (handlers.empty()) subscribers_.erase(it);
                return true;
            }
            ++it;
        }
        return false;
    }

    template <typename EventT>
    std::size_t publish(const EventT& event) const {
        std::vector<Callback> callbacks;
        {
            std::lock_guard<std::mutex> lock(mutex_);
            const auto it = subscribers_.find(std::type_index(typeid(EventT)));
            if (it == subscribers_.end()) return 0;
            callbacks.reserve(it->second.size());
            for (const auto& subscriber : it->second)
                callbacks.push_back(subscriber.callback);
        }
        for (const auto& callback : callbacks) callback(&event);
        return callbacks.size();
    }

    template <typename EventT>
    [[nodiscard]] std::size_t subscriberCount() const {
        std::lock_guard<std::mutex> lock(mutex_);
        const auto it = subscribers_.find(std::type_index(typeid(EventT)));
        return it == subscribers_.end() ? 0 : it->second.size();
    }

    void clear() {
        std::lock_guard<std::mutex> lock(mutex_);
        subscribers_.clear();
    }

    [[nodiscard]] bool empty() const {
        std::lock_guard<std::mutex> lock(mutex_);
        return subscribers_.empty();
    }

private:
    using Callback = std::function<void(const void*)>;
    struct Subscriber {
        SubscriptionId id;
        Callback callback;
    };

    mutable std::mutex mutex_;
    std::unordered_map<std::type_index, std::vector<Subscriber>> subscribers_;
    std::atomic<SubscriptionId> nextId_{1};
};

} // namespace nexora::events
