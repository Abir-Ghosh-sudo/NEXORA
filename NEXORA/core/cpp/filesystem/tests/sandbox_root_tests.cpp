#include <nexora/filesystem/sandbox_root.hpp>

#include <cassert>
#include <filesystem>
#include <iostream>

int main()
{
    using nexora::filesystem::SandboxRoot;

    const auto rootPath = std::filesystem::temp_directory_path() /
        "nexora_sandbox_root_policy_test";
    std::error_code error;
    std::filesystem::create_directories(rootPath, error);
    assert(!error);

    const auto sandboxResult = SandboxRoot::create(rootPath);
    assert(sandboxResult.hasValue());

    const auto valid = sandboxResult.value().resolve("workspace/project.txt");
    assert(valid.hasValue());
    assert(valid.value().lexically_relative(sandboxResult.value().root()) ==
        std::filesystem::path("workspace/project.txt"));

    const auto traversal = sandboxResult.value().resolve("../outside.txt");
    assert(traversal.hasError());
    assert(traversal.error().code ==
        nexora::runtime::ErrorCode::SecurityViolation);

    const auto absolute = sandboxResult.value().resolve(rootPath / "escape.txt");
    assert(absolute.hasError());

    const auto empty = sandboxResult.value().resolve({});
    assert(empty.hasError());

    const auto missingRoot = SandboxRoot::create(
        rootPath / "does-not-exist"
    );
    assert(missingRoot.hasError());

    const auto symlinkPath = rootPath / "escape-link";
    const auto outsidePath = std::filesystem::temp_directory_path() /
        "nexora_sandbox_outside_target";
    std::filesystem::create_directories(outsidePath, error);
    assert(!error);

    error.clear();
    std::filesystem::create_directory_symlink(
        outsidePath, symlinkPath, error
    );
    if (!error) {
        const auto symlinkEscape =
            sandboxResult.value().resolve("escape-link/secret.txt");
        assert(symlinkEscape.hasError());
        std::filesystem::remove(symlinkPath, error);
    }

    std::filesystem::remove_all(rootPath, error);
    std::filesystem::remove_all(outsidePath, error);

    std::cout << "NEXORA sandbox path-policy tests passed.\n";
    return 0;
}
