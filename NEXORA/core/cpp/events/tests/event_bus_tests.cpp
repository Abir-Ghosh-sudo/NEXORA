#include "nexora/events/event_bus.hpp"

#include <algorithm>
#include <atomic>
#include <cassert>
#include <condition_variable>
#include <cstddef>
#include <future>
#include <iostream>
#include <mutex>
#include <stdexcept>
#include <thread>
#include <vector>

using nexora::events::EventBus;

namespace {
struct UserCreated {
    int id;
};

struct SystemShutdown {
    int exitCode;
};

bool testBasicPublishAndUnsubscribe() {
    EventBus bus;
    assert(bus.empty());
    assert(bus.subscriberCount<UserCreated>() == 0);

    int receivedId = 0;
    const auto first = bus.subscribe<UserCreated>(
        [&](const UserCreated& event) { receivedId = event.id; }
    );
    assert(first != 0);
    assert(bus.subscriberCount<UserCreated>() == 1);
    assert(bus.publish(UserCreated{42}) == 1);
    assert(receivedId == 42);

    int secondCalls = 0;
    const auto second = bus.subscribe<UserCreated>(
        [&](const UserCreated&) { ++secondCalls; }
    );
    assert(second != 0);
    assert(bus.publish(UserCreated{7}) == 2);
    assert(secondCalls == 1);

    assert(bus.unsubscribe(first));
    assert(!bus.unsubscribe(first));
    assert(!bus.unsubscribe(0));
    assert(!bus.unsubscribe(999999));
    assert(bus.subscriberCount<UserCreated>() == 1);
    assert(bus.publish(UserCreated{9}) == 1);
    assert(secondCalls == 2);

    assert(bus.unsubscribe(second));
    assert(bus.empty());
    return true;
}

bool testTypedIsolationAndEmptyHandler() {
    EventBus bus;
    int shutdownCode = 0;
    const auto shutdown = bus.subscribe<SystemShutdown>(
        [&](const SystemShutdown& event) { shutdownCode = event.exitCode; }
    );

    std::function<void(const UserCreated&)> emptyHandler;
    assert(bus.subscribe<UserCreated>(emptyHandler) == 0);
    assert(bus.publish(UserCreated{1}) == 0);
    assert(bus.publish(SystemShutdown{7}) == 1);
    assert(shutdownCode == 7);
    assert(bus.subscriberCount<UserCreated>() == 0);
    assert(bus.subscriberCount<SystemShutdown>() == 1);
    assert(bus.unsubscribe(shutdown));
    return true;
}

bool testReentrantSubscriptionChanges() {
    EventBus bus;
    int originalCalls = 0;
    int lateCalls = 0;
    EventBus::SubscriptionId original = 0;

    original = bus.subscribe<UserCreated>([&](const UserCreated&) {
        ++originalCalls;
        assert(bus.unsubscribe(original));
        (void)bus.subscribe<UserCreated>(
            [&](const UserCreated&) { ++lateCalls; }
        );
    });

    assert(bus.publish(UserCreated{1}) == 1);
    assert(originalCalls == 1 && lateCalls == 0);
    assert(bus.publish(UserCreated{2}) == 1);
    assert(originalCalls == 1 && lateCalls == 1);
    return true;
}

bool testSnapshotSurvivesConcurrentUnsubscribe() {
    EventBus bus;
    std::promise<void> callbackEntered;
    std::promise<void> allowCallbackToFinish;
    auto finishSignal = allowCallbackToFinish.get_future().share();

    const auto subscription = bus.subscribe<UserCreated>(
        [&](const UserCreated&) {
            callbackEntered.set_value();
            finishSignal.wait();
        }
    );

    std::atomic<std::size_t> published{0};
    std::thread publisher([&] {
        published.store(bus.publish(UserCreated{3}), std::memory_order_release);
    });

    callbackEntered.get_future().wait();
    assert(bus.unsubscribe(subscription));
    assert(bus.subscriberCount<UserCreated>() == 0);
    allowCallbackToFinish.set_value();
    publisher.join();

    assert(published.load(std::memory_order_acquire) == 1);
    assert(bus.publish(UserCreated{4}) == 0);
    return true;
}

bool testConcurrentSubscriptionIdsAndPublish() {
    EventBus bus;
    constexpr int threadCount = 8;
    constexpr int subscriptionsPerThread = 128;
    constexpr std::size_t expected = threadCount * subscriptionsPerThread;

    std::mutex idsMutex;
    std::vector<EventBus::SubscriptionId> ids;
    ids.reserve(expected);

    std::vector<std::thread> workers;
    workers.reserve(threadCount);
    for (int threadIndex = 0; threadIndex < threadCount; ++threadIndex) {
        workers.emplace_back([&] {
            std::vector<EventBus::SubscriptionId> local;
            local.reserve(subscriptionsPerThread);
            for (int index = 0; index < subscriptionsPerThread; ++index) {
                const auto id = bus.subscribe<UserCreated>(
                    [](const UserCreated&) {}
                );
                assert(id != 0);
                local.push_back(id);
            }

            std::lock_guard<std::mutex> lock(idsMutex);
            ids.insert(ids.end(), local.begin(), local.end());
        });
    }

    for (auto& worker : workers) {
        worker.join();
    }

    assert(ids.size() == expected);
    std::sort(ids.begin(), ids.end());
    assert(std::adjacent_find(ids.begin(), ids.end()) == ids.end());
    assert(bus.subscriberCount<UserCreated>() == expected);
    assert(bus.publish(UserCreated{5}) == expected);
    return true;
}

bool testHandlerExceptionPropagation() {
    EventBus bus;
    int laterHandlerCalls = 0;

    const auto throwing = bus.subscribe<UserCreated>(
        [](const UserCreated&) { throw std::runtime_error("handler failure"); }
    );
    const auto later = bus.subscribe<UserCreated>(
        [&](const UserCreated&) { ++laterHandlerCalls; }
    );

    bool exceptionObserved = false;
    try {
        (void)bus.publish(UserCreated{6});
    } catch (const std::runtime_error&) {
        exceptionObserved = true;
    }

    assert(exceptionObserved);
    assert(laterHandlerCalls == 0);
    assert(bus.unsubscribe(throwing));
    assert(bus.publish(UserCreated{7}) == 1);
    assert(laterHandlerCalls == 1);
    assert(bus.unsubscribe(later));
    return true;
}

bool testClear() {
    EventBus bus;
    const auto first = bus.subscribe<UserCreated>([](const UserCreated&) {});
    const auto second = bus.subscribe<SystemShutdown>([](const SystemShutdown&) {});
    assert(first != 0 && second != 0);
    assert(!bus.empty());

    bus.clear();
    assert(bus.empty());
    assert(bus.subscriberCount<UserCreated>() == 0);
    assert(bus.subscriberCount<SystemShutdown>() == 0);
    assert(!bus.unsubscribe(first));
    assert(!bus.unsubscribe(second));
    return true;
}
} // namespace

int main() {
    assert(testBasicPublishAndUnsubscribe());
    assert(testTypedIsolationAndEmptyHandler());
    assert(testReentrantSubscriptionChanges());
    assert(testSnapshotSurvivesConcurrentUnsubscribe());
    assert(testConcurrentSubscriptionIdsAndPublish());
    assert(testHandlerExceptionPropagation());
    assert(testClear());

    std::cout << "[PASS] EventBus basic publish/unsubscribe\n";
    std::cout << "[PASS] Event type isolation and empty handlers\n";
    std::cout << "[PASS] Reentrant subscription changes\n";
    std::cout << "[PASS] In-flight snapshot survives unsubscribe\n";
    std::cout << "[PASS] Concurrent subscription ID uniqueness\n";
    std::cout << "[PASS] Handler exception propagation\n";
    std::cout << "[PASS] Clear and subscriber accounting\n";
    return 0;
}
