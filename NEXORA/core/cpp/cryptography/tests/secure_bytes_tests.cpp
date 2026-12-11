#include <nexora/cryptography/secure_bytes.hpp>
#include <cassert>
#include <cstdint>
#include <iostream>
#include <type_traits>
#include <utility>
#include <vector>

using nexora::security::cryptography::SecureBytes;

static_assert(!std::is_copy_constructible_v<SecureBytes>);
static_assert(!std::is_copy_assignable_v<SecureBytes>);
static_assert(std::is_nothrow_move_constructible_v<SecureBytes>);
static_assert(std::is_nothrow_move_assignable_v<SecureBytes>);

int main() {
    SecureBytes original(std::vector<std::uint8_t>{0x10U, 0x20U, 0x30U});
    assert(original.size() == 3U);

    SecureBytes moved(std::move(original));
    assert(original.empty());
    assert(moved.size() == 3U);
    assert(moved.view()[0] == 0x10U);
    assert(moved.view()[1] == 0x20U);
    assert(moved.view()[2] == 0x30U);

    SecureBytes destination(std::vector<std::uint8_t>{0xFFU, 0xEEU});
    destination = std::move(moved);
    assert(moved.empty());
    assert(destination.size() == 3U);
    assert(destination.view()[0] == 0x10U);

    destination = std::move(destination);
    assert(destination.size() == 3U);
    destination.clear();
    assert(destination.empty());
    assert(destination.view().empty());

    std::cout << "SecureBytes move-only ownership and clear tests passed.\\n";
    return 0;
}
