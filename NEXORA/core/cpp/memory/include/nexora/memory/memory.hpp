#pragma once
#include <cstddef>
#include <exception>
#include <memory_resource>
#include <limits>
#include <new>
#include <mutex>
#include <stdexcept>
#include <unordered_map>
#include <utility>
namespace nexora::memory {
struct MemoryStats final {
    std::size_t currentBytes{0}, peakBytes{0}, currentAllocations{0};
    std::size_t totalAllocations{0}, totalDeallocations{0};
};
/** Thread-safe PMR resource; serializes calls to its upstream resource.
 * The upstream resource must outlive this object. Internal bookkeeping uses
 * the global allocator and is excluded from reported statistics.
 */
class TrackingMemoryResource final : public std::pmr::memory_resource {
public:
    explicit TrackingMemoryResource(std::pmr::memory_resource* upstream = std::pmr::get_default_resource())
        : upstream_(upstream != nullptr ? upstream : std::pmr::get_default_resource()) {}
    TrackingMemoryResource(const TrackingMemoryResource&) = delete;
    TrackingMemoryResource& operator=(const TrackingMemoryResource&) = delete;
    TrackingMemoryResource(TrackingMemoryResource&&) = delete;
    TrackingMemoryResource& operator=(TrackingMemoryResource&&) = delete;
    [[nodiscard]] MemoryStats stats() const { std::lock_guard<std::mutex> lock(mutex_); return stats_; }
    [[nodiscard]] bool hasOutstandingAllocations() const { std::lock_guard<std::mutex> lock(mutex_); return stats_.currentAllocations != 0; }
    [[nodiscard]] std::size_t outstandingBytes() const { std::lock_guard<std::mutex> lock(mutex_); return stats_.currentBytes; }
private:
    struct Allocation { std::size_t bytes; std::size_t alignment; };
    void* do_allocate(std::size_t bytes, std::size_t alignment) override {
        std::lock_guard<std::mutex> lock(mutex_);
        constexpr auto maxValue = std::numeric_limits<std::size_t>::max();
        if (bytes > maxValue - stats_.currentBytes ||
            stats_.currentAllocations == maxValue ||
            stats_.totalAllocations == maxValue) {
            throw std::bad_alloc();
        }
        void* pointer = upstream_->allocate(bytes, alignment);
        try {
            const auto inserted = allocations_.emplace(pointer, Allocation{bytes, alignment});
            if (!inserted.second) std::terminate();
        } catch (...) {
            upstream_->deallocate(pointer, bytes, alignment);
            throw;
        }
        stats_.currentBytes += bytes;
        ++stats_.currentAllocations;
        ++stats_.totalAllocations;
        if (stats_.currentBytes > stats_.peakBytes) stats_.peakBytes = stats_.currentBytes;
        return pointer;
    }
    void do_deallocate(void* pointer, std::size_t bytes, std::size_t alignment) override {
        std::lock_guard<std::mutex> lock(mutex_);
        const auto it = allocations_.find(pointer);
        if (it == allocations_.end() || it->second.bytes != bytes || it->second.alignment != alignment)
            std::terminate();
        const Allocation allocation = it->second;
        allocations_.erase(it);
        stats_.currentBytes -= allocation.bytes;
        --stats_.currentAllocations;
        ++stats_.totalDeallocations;
        upstream_->deallocate(pointer, allocation.bytes, allocation.alignment);
    }
    bool do_is_equal(const std::pmr::memory_resource& other) const noexcept override { return this == &other; }
    std::pmr::memory_resource* upstream_;
    mutable std::mutex mutex_;
    std::unordered_map<void*, Allocation> allocations_;
    MemoryStats stats_{};
};
/** Move-only RAII owner for a raw PMR allocation. Resource must outlive it. */
class UniqueBuffer final {
public:
    explicit UniqueBuffer(std::size_t size, std::pmr::memory_resource* resource = std::pmr::get_default_resource(),
                          std::size_t alignment = alignof(std::max_align_t))
        : resource_(resource), size_(size), alignment_(alignment) {
        if (resource_ == nullptr) throw std::invalid_argument("UniqueBuffer requires a memory resource");
        if (alignment_ == 0 || (alignment_ & (alignment_ - 1)) != 0)
            throw std::invalid_argument("Alignment must be a non-zero power of two");
        if (size_ != 0) data_ = resource_->allocate(size_, alignment_);
    }
    UniqueBuffer(const UniqueBuffer&) = delete;
    UniqueBuffer& operator=(const UniqueBuffer&) = delete;
    UniqueBuffer(UniqueBuffer&& other) noexcept
        : resource_(std::exchange(other.resource_, nullptr)), data_(std::exchange(other.data_, nullptr)),
          size_(std::exchange(other.size_, 0)), alignment_(std::exchange(other.alignment_, alignof(std::max_align_t))) {}
    UniqueBuffer& operator=(UniqueBuffer&& other) noexcept {
        if (this != &other) {
            reset(); resource_ = std::exchange(other.resource_, nullptr);
            data_ = std::exchange(other.data_, nullptr); size_ = std::exchange(other.size_, 0);
            alignment_ = std::exchange(other.alignment_, alignof(std::max_align_t));
        }
        return *this;
    }
    ~UniqueBuffer() { reset(); }
    [[nodiscard]] void* data() noexcept { return data_; }
    [[nodiscard]] const void* data() const noexcept { return data_; }
    [[nodiscard]] std::size_t size() const noexcept { return size_; }
    [[nodiscard]] std::size_t alignment() const noexcept { return alignment_; }
    [[nodiscard]] explicit operator bool() const noexcept { return data_ != nullptr; }
    void reset() noexcept { if (data_ != nullptr) { resource_->deallocate(data_, size_, alignment_); data_ = nullptr; size_ = 0; } }
private:
    std::pmr::memory_resource* resource_{std::pmr::get_default_resource()};
    void* data_{nullptr};
    std::size_t size_{0}, alignment_{alignof(std::max_align_t)};
};
} // namespace nexora::memory
