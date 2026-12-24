// SPDX-License-Identifier: MPL-2.0
#ifndef __INCL_LYNTRA_CONCURRENT_POLICY_H__
#define __INCL_LYNTRA_CONCURRENT_POLICY_H__
#include <cstddef>
#include <cstdint>
#include <concepts>
#include <atomic>
#include <new>

#ifdef __cpp_lib_hardware_interference_size
#define CACHE_SIZE std::hardware_destructive_interference_size
#endif

enum class ConcurrencyPolicy : uint8_t {
    // Single-Producer Single-Consumer
    SPSC,
    // Multi-Producer Single-Consumer
    MPSC,
    // Single-Producer Multi-Consumer
    SPMC,
    // Multi-Producer Multi-Consumer
    MPMC,

    // Non-Atomic Based
    // Single-Producer Single-Consumer
    SPSC_UNSAFE
};

struct SPSC {}; // Single-Producer Single-Consumer
struct MPSC {}; // Multi-Producer Single-Consumer
struct SPMC {}; // Single-Producer Multi-Consumer
struct MPMC {}; // Multi-Producer Multi-Consumer

struct SPSC_UNSAFE {}; // Fast Single-Producer Single-Consumer (Non-atomic)
struct ZeroCopy {}; // Zero-Copy 일단 Ringbuffer에서만 사용

template<typename T>
concept ConcurrentPolicy =
std::same_as<T, SPSC> ||
std::same_as<T, MPSC> ||
std::same_as<T, SPMC> ||
std::same_as<T, MPMC> ||
std::same_as<T, SPSC_UNSAFE> ||
std::same_as<T, ZeroCopy>;

struct alignas(CACHE_SIZE) CacheLineAtomic {
public:
    std::atomic<size_t> value = 0;
private:
	char padding[CACHE_SIZE - sizeof(std::atomic<size_t>)]{};
};
static_assert(sizeof(CacheLineAtomic) == CACHE_SIZE);
static_assert(alignof(CacheLineAtomic) == CACHE_SIZE);

struct CacheLineCached {
    alignas(CACHE_SIZE) size_t value = 0;
    size_t cachedValue = 0;
};

template<typename Derived>
class CRTPContainer {
protected:
    Derived& DerivedImpl() noexcept {
        return static_cast<Derived&>(*this);
    }
    const Derived& DerivedImpl() const noexcept {
        return static_cast<const Derived&>(*this);
    }
};

#endif //__INCL_LYNTRA_CONCURRENT_POLICY_H__