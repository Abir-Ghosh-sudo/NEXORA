#include "nexora/events/event_bus.hpp"
#include <cassert>
#include <iostream>
#include <string>

using nexora::events::EventBus;

namespace {
struct UserCreated { int id; std::string name; };
struct SystemShutdown { int exitCode; };
}

int main() {
    EventBus bus;
    assert(bus.empty());
    assert(bus.subscriberCount<UserCreated>() == 0);

    int receivedId = 0;
    std::string receivedName;
    const auto first = bus.subscribe<UserCreated>([&](const UserCreated& e) {
        receivedId = e.id;
        receivedName = e.name;
    });
    assert(first != 0);
    assert(bus.subscriberCount<UserCreated>() == 1);

    const UserCreated user{42, "NEXORA"};
    assert(bus.publish(user) == 1);
    assert(receivedId == 42);
    assert(receivedName == "NEXORA");

    int secondCalls = 0;
    const auto second = bus.subscribe<UserCreated>([&](const UserCreated&) {
        ++secondCalls;
    });
    assert(second != 0);
    assert(bus.publish(user) == 2);
    assert(secondCalls == 1);

    int shutdownCode = 0;
    const auto shutdown = bus.subscribe<SystemShutdown>([&](const SystemShutdown& e) {
        shutdownCode = e.exitCode;
    });
    assert(bus.publish(SystemShutdown{7}) == 1);
    assert(shutdownCode == 7);
    assert(bus.subscriberCount<SystemShutdown>() == 1);

    assert(bus.unsubscribe(first));
    assert(!bus.unsubscribe(first));
    assert(bus.subscriberCount<UserCreated>() == 1);
    assert(bus.publish(user) == 1);
    assert(!bus.unsubscribe(999999));

    EventBus reentrant;
    int originalCalls = 0;
    int lateCalls = 0;
    EventBus::SubscriptionId original = 0;
    original = reentrant.subscribe<UserCreated>([&](const UserCreated&) {
        ++originalCalls;
        reentrant.unsubscribe(original);
        reentrant.subscribe<UserCreated>([&](const UserCreated&) { ++lateCalls; });
    });
    assert(reentrant.publish(user) == 1);
    assert(originalCalls == 1 && lateCalls == 0);
    assert(reentrant.publish(user) == 1);
    assert(originalCalls == 1 && lateCalls == 1);

    bus.clear();
    assert(bus.empty());
    assert(bus.subscriberCount<UserCreated>() == 0);
    assert(bus.subscriberCount<SystemShutdown>() == 0);
    assert(!bus.unsubscribe(second));
    assert(!bus.unsubscribe(shutdown));

    std::cout << "[PASS] EventBus tests completed successfully.\n";
    return 0;
}
