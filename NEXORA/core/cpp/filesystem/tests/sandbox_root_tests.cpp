#include <nexora/filesystem/sandbox_root.hpp>

#include <cassert>
#include <cstdint>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <vector>

int main()
{
    using nexora::filesystem::SandboxRoot;

    const auto base = std::filesystem::temp_directory_path();
    const auto rootPath = base / "nexora_sandbox_handle_test";
    const auto outsidePath = base / "nexora_sandbox_handle_outside";
    std::error_code error;
    std::filesystem::remove_all(rootPath, error);
    std::filesystem::remove_all(outsidePath, error);
    std::filesystem::create_directories(rootPath / "nested", error);
    assert(!error);
    std::filesystem::create_directories(outsidePath, error);
    assert(!error);

    const std::vector<std::uint8_t> expected{0x00U, 0x11U, 0x80U, 0xffU};
    {
        std::ofstream output(rootPath / "nested" / "inside.bin",
                             std::ios::binary);
        output.write(reinterpret_cast<const char*>(expected.data()),
                     static_cast<std::streamsize>(expected.size()));
        assert(output.good());
    }
    {
        std::ofstream output(outsidePath / "secret.bin", std::ios::binary);
        output << "outside";
        assert(output.good());
    }

    auto created = SandboxRoot::create(rootPath);
    assert(created.hasValue());
    auto& sandbox = created.value();

    const auto traversal = sandbox.readFile("../nexora_sandbox_handle_outside/secret.bin");
    assert(traversal.hasError());

#ifndef _WIN32
    const auto link = rootPath / "nested" / "escape";
    std::filesystem::create_directory_symlink(outsidePath, link, error);
    if (!error) {
        const auto symlinkRead = sandbox.readFile("nested/escape/secret.bin");
        assert(symlinkRead.hasError());
        std::filesystem::remove(link, error);
    }

    const auto valid = sandbox.readFile("nested/inside.bin");
    assert(valid.hasValue());
    assert(valid.value() == expected);
#else
    const auto valid = sandbox.readFile("nested/inside.bin");
    assert(valid.hasError());
#endif

    std::filesystem::remove_all(rootPath, error);
    std::filesystem::remove_all(outsidePath, error);
    std::cout << "NEXORA sandbox handle tests passed.\n";
    return 0;
}
