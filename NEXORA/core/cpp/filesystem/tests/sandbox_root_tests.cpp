#include <nexora/filesystem/sandbox_root.hpp>

#include <cassert>
#include <cstdint>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <string>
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
        std::ofstream output(rootPath / "nested" / "inside.bin", std::ios::binary);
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

    assert(sandbox.readFile("../nexora_sandbox_handle_outside/secret.bin").hasError());
    assert(sandbox.writeFile("../nexora_sandbox_handle_outside/pwned", expected).hasError());
    assert(sandbox.removeFile("../nexora_sandbox_handle_outside/secret.bin").hasError());
    const std::string nulPath("nested/hidden\0suffix", 20U);
    assert(sandbox.readFile(std::filesystem::path(nulPath)).hasError());
    assert(sandbox.writeFile(std::filesystem::path(nulPath), expected).hasError());

#ifndef _WIN32
    const auto link = rootPath / "nested" / "escape";
    std::filesystem::create_directory_symlink(outsidePath, link, error);
    if (!error) {
        assert(sandbox.readFile("nested/escape/secret.bin").hasError());
        assert(sandbox.writeFile("nested/escape/pwned", expected).hasError());
        std::filesystem::remove(link, error);
    }

    const auto valid = sandbox.readFile("nested/inside.bin");
    assert(valid.hasValue());
    assert(valid.value() == expected);
    assert(sandbox.readFile("nested").hasError());
    assert(sandbox.writeFile("nested", expected).hasError());
    assert(sandbox.removeFile("nested").hasError());

    const std::vector<std::uint8_t> written{0xdeU, 0xadU, 0xbeU, 0xefU};
    std::vector<std::uint8_t> oversized((64U * 1024U * 1024U) + 1U, 0x5aU);
    const auto oversizedWrite = sandbox.writeFile("nested/too-large.bin", oversized);
    assert(oversizedWrite.hasError());
    assert(oversizedWrite.error().code ==
           nexora::runtime::ErrorCode::ResourceLimitExceeded);
    assert(!std::filesystem::exists(rootPath / "nested" / "too-large.bin"));
    oversized.clear();

    assert(sandbox.writeFile("nested/new.bin", written).hasValue());
    const auto roundTrip = sandbox.readFile("nested/new.bin");
    assert(roundTrip.hasValue());
    assert(roundTrip.value() == written);

    const std::vector<std::uint8_t> replacement{0xaaU, 0xbbU};
    assert(sandbox.writeFile("nested/new.bin", replacement).hasValue());
    const auto replaced = sandbox.readFile("nested/new.bin");
    assert(replaced.hasValue());
    assert(replaced.value() == replacement);

    const std::vector<std::uint8_t> empty;
    assert(sandbox.writeFile("nested/empty.bin", empty).hasValue());
    const auto emptyRead = sandbox.readFile("nested/empty.bin");
    assert(emptyRead.hasValue());
    assert(emptyRead.value().empty());
    assert(sandbox.removeFile("nested/empty.bin").hasValue());

    const auto outsideSecret = outsidePath / "secret.bin";
    assert(std::filesystem::exists(outsideSecret));
    const auto hardLink = rootPath / "nested" / "outside-hardlink";
    std::filesystem::create_hard_link(outsideSecret, hardLink, error);
    if (!error) {
        // Atomic replacement changes only the sandbox directory entry; it
        // cannot modify the external inode referenced by the original link.
        assert(sandbox.writeFile("nested/outside-hardlink", written).hasValue());
        std::ifstream unchanged(outsideSecret, std::ios::binary);
        std::string outsideContents;
        unchanged >> outsideContents;
        assert(outsideContents == "outside");
        assert(std::filesystem::file_size(hardLink) == written.size());
        std::filesystem::remove(hardLink, error);
    }

    assert(sandbox.removeFile("nested/new.bin").hasValue());
    assert(!std::filesystem::exists(rootPath / "nested" / "new.bin"));
    assert(sandbox.removeFile("nested/inside.bin").hasValue());

    const auto finalLink = rootPath / "nested" / "final-link";
    std::filesystem::create_symlink(outsideSecret, finalLink, error);
    if (!error) {
        assert(sandbox.readFile("nested/final-link").hasError());
        assert(sandbox.writeFile("nested/final-link", written).hasValue());
        assert(std::filesystem::exists(outsideSecret));
        assert(std::filesystem::is_symlink(finalLink) == false);
    }
#else
    assert(sandbox.readFile("nested/inside.bin").hasError());
    assert(sandbox.writeFile("nested/inside.bin", expected).hasError());
    assert(sandbox.removeFile("nested/inside.bin").hasError());
#endif

    std::filesystem::remove_all(rootPath, error);
    std::filesystem::remove_all(outsidePath, error);
    std::cout << "NEXORA sandbox handle tests passed.\n";
    return 0;
}
