#pragma once

#include <array>
#include <atomic>
#include <cstddef>
#include <memory>
#include <stdexcept>

// Lock-free circular buffer for D synchronized value streams.
//
// Threading contract: this type is strictly single-producer/single-consumer.
// Exactly one thread may call push/push_many, and exactly one different thread
// may call pop/pop_many. Multiple producers or multiple consumers are not safe.
template <typename T, std::size_t D>
class SPSCVectorCircularBuffer
{
private:
    std::array<std::unique_ptr<T[]>, D> data_;
    std::size_t capacity_;
    std::size_t mask_;
    alignas(64) std::atomic<std::size_t> front_{0};
    alignas(64) std::atomic<std::size_t> back_{0};
    static std::size_t pow2UpperBound(const std::size_t n)
    {
        std::size_t max_pow2_for_size_t = (std::size_t)1 << (sizeof(std::size_t) * 8 - 1);
        if (n > max_pow2_for_size_t)
            throw std::length_error("Number is too big.");
        std::size_t p = 1;
        while (p < n)
            p <<= 1;
        return p;
    }

public:
    explicit SPSCVectorCircularBuffer(const std::size_t capacity);
    ~SPSCVectorCircularBuffer() = default;
    SPSCVectorCircularBuffer(const SPSCVectorCircularBuffer &) = delete;
    SPSCVectorCircularBuffer &operator=(const SPSCVectorCircularBuffer &) = delete;
    std::size_t capacity() const noexcept;
    bool empty() const noexcept;
    bool full() const noexcept;
    std::size_t size() const noexcept;
    std::size_t free_space() const noexcept;
    // Push
    bool push(const std::array<T, D> &val) noexcept;
    template <typename... Ptrs>
    bool push(Ptrs... ptrs) noexcept;
    // Pop
    bool pop(std::array<T, D> &val) noexcept;
    template <typename... Ptrs>
    bool pop(Ptrs... ptrs) noexcept;
    // Push many
    template <typename... Ptrs>
    std::size_t push_many(const std::size_t n, Ptrs... ptrs) noexcept;
    // Pop many
    template <typename... Ptrs>
    std::size_t pop_many(const std::size_t n, Ptrs... ptrs) noexcept;
};
