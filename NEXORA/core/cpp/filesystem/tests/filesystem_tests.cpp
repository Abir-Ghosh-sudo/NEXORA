#include <nexora/filesystem.hpp>

#include <cassert>
#include <cstdint>
#include <filesystem>
#include <iostream>
#include <vector>

int main()
{
    using nexora::filesystem::EntryType;
    using nexora::filesystem::FileSystem;

    const auto emptyPath = FileSystem::readFile({});
    assert(emptyPath.hasError());

    const auto root = std::filesystem::temp_directory_path() /
        "nexora_cpp_filesystem_bridge_test";
    const auto file = root / "payload.bin";

    const auto createResult = FileSystem::createDirectory(root);
    assert(createResult.hasValue());

    const std::vector<std::uint8_t> expected{
        0x00U, 0x01U, 0x7fU, 0x80U, 0xffU
    };

    const auto writeResult = FileSystem::writeFile(file, expected);
    assert(writeResult.hasValue());

    const auto readResult = FileSystem::readFile(file);
    assert(readResult.hasValue());
    assert(readResult.value() == expected);

    const auto metadataResult = FileSystem::metadata(file);
    assert(metadataResult.hasValue());
    assert(metadataResult.value().type == EntryType::RegularFile);
    assert(metadataResult.value().sizeBytes == expected.size());

    const auto removeResult = FileSystem::removeFile(file);
    assert(removeResult.hasValue());

    const auto removeDirectoryResult = FileSystem::removeDirectory(root);
    assert(removeDirectoryResult.hasValue());

    const auto missingResult = FileSystem::readFile(file);
    assert(missingResult.hasError());

    const auto missingDirectoryResult = FileSystem::removeDirectory(root);
    assert(missingDirectoryResult.hasError());

    std::cout << "NEXORA C++ Filesystem bridge tests passed.\n";
    return 0;
}
