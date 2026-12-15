#include "nexora/memory/memory.hpp"
#include <array>
#include <cassert>
#include <cstddef>
#include <cstdint>
#include <iostream>
#include <memory_resource>
#include <stdexcept>
#include <thread>
#include <utility>
#include <vector>
using nexora::memory::TrackingMemoryResource;
using nexora::memory::UniqueBuffer;

namespace {
class FailingMemoryResource final : public std::pmr::memory_resource {
private:
    void* do_allocate(std::size_t, std::size_t) override {
        throw std::bad_alloc();
    }
    void do_deallocate(void*, std::size_t, std::size_t) override {}
    bool do_is_equal(const std::pmr::memory_resource& other) const noexcept override {
        return this == &other;
    }
};
} // namespace

int main() {
    TrackingMemoryResource tracker;
    auto stats = tracker.stats();
    assert(stats.currentBytes == 0 && stats.peakBytes == 0 && stats.currentAllocations == 0);
    assert(stats.totalAllocations == 0 && stats.totalDeallocations == 0 && !tracker.hasOutstandingAllocations());

    // Zero-byte PMR allocations still have an allocation identity and must be tracked.
    void* zeroByte = tracker.allocate(0, alignof(std::max_align_t));
    assert(tracker.stats().currentAllocations == 1 && tracker.stats().currentBytes == 0);
    tracker.deallocate(zeroByte, 0, alignof(std::max_align_t));
    assert(!tracker.hasOutstandingAllocations());

    FailingMemoryResource failingUpstream;
    TrackingMemoryResource failingTracker(&failingUpstream);
    bool allocationFailed = false;
    try {
        (void)failingTracker.allocate(32, alignof(std::max_align_t));
    } catch (const std::bad_alloc&) {
        allocationFailed = true;
    }
    const auto failedStats = failingTracker.stats();
    assert(allocationFailed && failedStats.currentBytes == 0 &&
           failedStats.currentAllocations == 0 && failedStats.totalAllocations == 0);

    void* first = tracker.allocate(128, alignof(std::max_align_t));
    void* second = tracker.allocate(64, alignof(std::max_align_t));
    stats = tracker.stats();
    assert(stats.currentBytes == 192 && stats.peakBytes == 192 && stats.currentAllocations == 2 && stats.totalAllocations == 3 && stats.totalDeallocations == 1);
    tracker.deallocate(first, 128, alignof(std::max_align_t));
    tracker.deallocate(second, 64, alignof(std::max_align_t));
    stats = tracker.stats();
    assert(stats.currentBytes == 0 && stats.currentAllocations == 0 && stats.totalDeallocations == 3 && stats.peakBytes == 192);
    constexpr std::size_t overAlignment = 64;
    void* aligned = tracker.allocate(256, overAlignment);
    assert(reinterpret_cast<std::uintptr_t>(aligned) % overAlignment == 0);
    tracker.deallocate(aligned, 256, overAlignment);
    {
        std::pmr::vector<int> values(&tracker);
        for (int value = 0; value < 100; ++value) values.push_back(value);
        assert(values.size() == 100 && values.front() == 0 && values.back() == 99);
        assert(tracker.hasOutstandingAllocations());
    }
    assert(!tracker.hasOutstandingAllocations());
    {
        UniqueBuffer buffer(512, &tracker);
        assert(static_cast<bool>(buffer) && buffer.data() != nullptr && buffer.size() == 512);
        assert(tracker.outstandingBytes() == 512);
        buffer.reset();
        buffer.reset();
        assert(!static_cast<bool>(buffer) && tracker.outstandingBytes() == 0);
    }
    assert(tracker.outstandingBytes() == 0);
    {
        UniqueBuffer empty(0, &tracker);
        assert(!static_cast<bool>(empty) && empty.data() == nullptr && empty.size() == 0);
    }
    {
        UniqueBuffer original(96, &tracker);
        void* address = original.data();
        UniqueBuffer moved(std::move(original));
        assert(!static_cast<bool>(original) && moved.data() == address && moved.size() == 96);
    }
    assert(tracker.outstandingBytes() == 0);
    {
        UniqueBuffer source(80, &tracker), destination(40, &tracker);
        destination = std::move(source);
        assert(!static_cast<bool>(source) && destination.size() == 80 && tracker.outstandingBytes() == 80);
        destination = std::move(destination);
        assert(destination.size() == 80 && tracker.outstandingBytes() == 80);
    }
    assert(tracker.outstandingBytes() == 0);
    bool rejected = false;
    try { UniqueBuffer invalid(16, &tracker, 3); } catch (const std::invalid_argument&) { rejected = true; }
    assert(rejected && !tracker.hasOutstandingAllocations());
    const auto before = tracker.stats();
    constexpr int threadCount = 6, allocationsPerThread = 100;
    std::array<std::thread, threadCount> workers;
    for (auto& worker : workers) worker = std::thread([&tracker] {
        std::vector<void*> allocations;
        allocations.reserve(allocationsPerThread);
        for (int i = 0; i < allocationsPerThread; ++i) allocations.push_back(tracker.allocate(32, alignof(std::max_align_t)));
        for (void* pointer : allocations) tracker.deallocate(pointer, 32, alignof(std::max_align_t));
    });
    for (auto& worker : workers) worker.join();
    stats = tracker.stats();
    assert(stats.currentBytes == 0 && stats.currentAllocations == 0);
    assert(stats.totalAllocations == before.totalAllocations + threadCount * allocationsPerThread);
    assert(stats.totalDeallocations == stats.totalAllocations && stats.peakBytes >= 256);
    std::cout << "[PASS] Memory management tests completed successfully.\n";
}
