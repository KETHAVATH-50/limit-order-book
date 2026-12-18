#pragma once
#include <array>
#include <atomic>
#include <cstddef>
#include <type_traits>

namespace lob {
// Exactly one producer and one consumer. One slot is reserved to detect full.
template<class T, std::size_t N>
class Ring {
    static_assert(N > 1 && (N & (N-1)) == 0);
    static_assert(std::is_trivially_copyable_v<T>);
    static_assert(std::atomic<std::size_t>::is_always_lock_free);
    alignas(64) std::atomic<std::size_t> read_{0};
    alignas(64) std::atomic<std::size_t> write_{0};
    alignas(64) std::array<T,N> data_{};
public:
    bool push(const T& value) {
        auto w = write_.load(std::memory_order_relaxed);
        auto next = (w+1) & (N-1);
        if (next == read_.load(std::memory_order_acquire)) return false;
        data_[w] = value;
        write_.store(next,std::memory_order_release);
        return true;
    }
    bool pop(T& out) {
        auto r = read_.load(std::memory_order_relaxed);
        if (r == write_.load(std::memory_order_acquire)) return false;
        out = data_[r];
        read_.store((r+1)&(N-1),std::memory_order_release);
        return true;
    }
};
}
