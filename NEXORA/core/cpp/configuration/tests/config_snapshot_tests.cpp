#include "nexora/configuration/config_snapshot.hpp"

#include <cassert>
#include <chrono>
#include <iostream>
#include <string>
#include <vector>

using namespace nexora::configuration;

int main()
{
    // Test 1: Default snapshot is empty.
    ConfigSnapshot emptySnapshot;
    assert(emptySnapshot.empty());
    assert(emptySnapshot.size() == 0);
    assert(emptySnapshot.keys().empty());

    // Test 2: Capture a collection of configuration values.
    ConfigSnapshot::Storage source{
        {"app.name", ConfigValue("NEXORA")},
        {"app.version", ConfigValue(1)},
        {"app.enabled", ConfigValue(true)}
    };

    const auto snapshot = ConfigSnapshot::capture(source);
    assert(!snapshot.empty());
    assert(snapshot.size() == 3);

    // Test 3: Snapshot contains the captured keys.
    assert(snapshot.contains("app.name"));
    assert(snapshot.contains("app.version"));
    assert(snapshot.contains("app.enabled"));
    assert(!snapshot.contains("missing"));

    // Test 4: Retrieve a captured value.
    const auto name = snapshot.get("app.name");
    assert(name.hasValue());
    assert(name.value().isString());
    assert(*name.value().asString() == "NEXORA");

    // Test 5: Retrieve a numeric value.
    const auto version = snapshot.get("app.version");
    assert(version.hasValue());
    assert(version.value().isInteger());
    assert(*version.value().asInteger() == 1);

    // Test 6: Retrieve a boolean value.
    const auto enabled = snapshot.get("app.enabled");
    assert(enabled.hasValue());
    assert(enabled.value().isBoolean());
    assert(*enabled.value().asBoolean());

    // Test 7: Missing key returns NotFound.
    const auto missing = snapshot.get("missing");
    assert(!missing.hasValue());
    assert(missing.error().code() == ConfigErrorCode::NotFound);

    // Test 8: Keys contains every captured key.
    const auto keys = snapshot.keys();
    assert(keys.size() == 3);

    // Test 9: Values are exposed as a read-only collection.
    assert(snapshot.values().size() == 3);
    assert(snapshot.values().at("app.name").isString());

    // Test 10: Restore snapshot into a destination collection.
    ConfigSnapshot::Storage restored{
        {"old.key", ConfigValue("old")}
    };
    const auto restoreResult = snapshot.restore(restored);
    assert(restoreResult.hasValue());
    assert(restoreResult.value());
    assert(restored.size() == 3);
    assert(restored.find("old.key") == restored.end());
    assert(restored.at("app.name").isString());
    assert(*restored.at("app.name").asString() == "NEXORA");

    // Test 11: Capture creates an independent copy.
    source.insert_or_assign("app.name", ConfigValue("Changed"));
    assert(*snapshot.get("app.name").value().asString() == "NEXORA");

    // Test 12: Snapshot has a creation timestamp.
    assert(snapshot.createdAt() <= std::chrono::system_clock::now());

    // Test 13: Clear removes all stored values.
    auto clearedSnapshot = ConfigSnapshot::capture(restored);
    clearedSnapshot.clear();
    assert(clearedSnapshot.empty());
    assert(clearedSnapshot.size() == 0);
    assert(clearedSnapshot.keys().empty());

    // Test 14: Clearing does not mutate the original snapshot.
    assert(snapshot.size() == 3);
    assert(snapshot.contains("app.name"));

    std::cout << "[PASS] ConfigSnapshot tests\n";
    return 0;
}
