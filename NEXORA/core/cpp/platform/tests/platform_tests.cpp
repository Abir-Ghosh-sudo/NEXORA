#include <nexora/platform.hpp>

#include <cassert>
#include <iostream>
#include <string>

int main()
{
    using nexora::platform::Environment;
    using nexora::platform::Platform;

    const auto infoResult = Platform::systemInfo();
    assert(infoResult.hasValue());

    const auto& info = infoResult.value();
    assert(!info.operatingSystem.empty());
    assert(!info.architecture.empty());
    assert(info.logicalProcessorCount > 0U);

    const auto pathResult = Environment::get("PATH");
    assert(pathResult.hasValue());
    assert(!pathResult.value().empty());

    const auto emptyNameResult = Environment::get("");
    assert(emptyNameResult.hasError());

    const std::string embeddedNulName("PATH\0IGNORED", 12);
    const auto embeddedNulResult = Environment::get(embeddedNulName);
    assert(embeddedNulResult.hasError());
    assert(embeddedNulResult.error().code == nexora::runtime::ErrorCode::ConfigurationInvalid);

    const auto missingResult =
        Environment::get("NEXORA_CPP_TEST_MISSING_ENV_9A31");
    assert(missingResult.hasError());
    assert(
        missingResult.error().code ==
        nexora::runtime::ErrorCode::ConfigurationNotFound
    );

    std::cout << "NEXORA C++ Platform bridge tests passed.\n";
    return 0;
}
