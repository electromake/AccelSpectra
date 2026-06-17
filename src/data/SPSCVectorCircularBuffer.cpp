#include "SPSCVectorCircularBuffer.hpp"

#include <cstring>
#include <type_traits>

template <typename T, std::size_t D>
SPSCVectorCircularBuffer<T, D>::SPSCVectorCircularBuffer(const std::size_t capacity)
{
    static_assert(std::is_trivially_copyable_v<T>, "SPSCVectorCircularBuffer requires trivially copyable value types.");

    if (capacity == 0)
        throw std::invalid_argument("Capacity must be > 0");

    capacity_ = pow2UpperBound(capacity);
    mask_ = capacity_ - 1;

    for (std::size_t i = 0; i < D; i++)
        data_[i] = std::make_unique<T[]>(capacity_);
}

template <typename T, std::size_t D>
std::size_t SPSCVectorCircularBuffer<T, D>::capacity() const noexcept { return capacity_; }

template <typename T, std::size_t D>
bool SPSCVectorCircularBuffer<T, D>::empty() const noexcept { return size() == 0; }

template <typename T, std::size_t D>
bool SPSCVectorCircularBuffer<T, D>::full() const noexcept { return size() == capacity_; }

template <typename T, std::size_t D>
std::size_t SPSCVectorCircularBuffer<T, D>::size() const noexcept
{
    const std::size_t front = front_.load(std::memory_order_acquire);
    const std::size_t back = back_.load(std::memory_order_acquire);
    return back - front;
}

template <typename T, std::size_t D>
std::size_t SPSCVectorCircularBuffer<T, D>::free_space() const noexcept { return capacity_ - size(); }

template <typename T, std::size_t D>
bool SPSCVectorCircularBuffer<T, D>::push(const std::array<T, D> &val) noexcept
{
    const std::size_t front = front_.load(std::memory_order_acquire);
    const std::size_t back = back_.load(std::memory_order_relaxed);
    if ((back - front) == capacity_)
        return false;
    for (std::size_t i = 0; i < D; i++)
        data_[i][back & mask_] = val[i];
    back_.store(back + 1, std::memory_order_release);
    return true;
}

template <typename T, std::size_t D>
template <typename... Ptrs>
bool SPSCVectorCircularBuffer<T, D>::push(Ptrs... ptrs) noexcept
{
    static_assert(sizeof...(ptrs) == D, "push() requires exactly D pointers");
    const std::size_t front = front_.load(std::memory_order_acquire);
    const std::size_t back = back_.load(std::memory_order_relaxed);
    if ((back - front) == capacity_)
        return false;
    const std::size_t idx = back & mask_;
    std::size_t i = 0;
    ((data_[i++][idx] = ptrs), ...);
    back_.store(back + 1, std::memory_order_release);
    return true;
}

template <typename T, std::size_t D>
bool SPSCVectorCircularBuffer<T, D>::pop(std::array<T, D> &val) noexcept
{
    std::size_t front = front_.load(std::memory_order_relaxed);
    const std::size_t back = back_.load(std::memory_order_acquire);
    if (back == front)
        return false;
    for (std::size_t i = 0; i < D; i++)
        val[i] = data_[i][front & mask_];
    front_.store(front + 1, std::memory_order_release);
    return true;
}

template <typename T, std::size_t D>
template <typename... Ptrs>
bool SPSCVectorCircularBuffer<T, D>::pop(Ptrs... ptrs) noexcept
{
    static_assert(sizeof...(ptrs) == D, "push() requires exactly D pointers");
    std::size_t front = front_.load(std::memory_order_relaxed);
    const std::size_t back = back_.load(std::memory_order_acquire);
    if (back == front)
        return false;
    const std::size_t idx = front & mask_;
    std::size_t i = 0;
    ((*ptrs = data_[i++][idx]), ...);
    front_.store(front + 1, std::memory_order_release);
    return true;
}

template <typename T, std::size_t D>
template <typename... Ptrs>
std::size_t SPSCVectorCircularBuffer<T, D>::push_many(const std::size_t n, Ptrs... ptrs) noexcept
{
    static_assert(sizeof...(ptrs) == D, "push_many() requires exactly D pointers");
    if (n == 0)
        return 0;

    if (((ptrs == nullptr) || ...))
        return 0;

    std::size_t back = back_.load(std::memory_order_relaxed);
    const std::size_t front = front_.load(std::memory_order_acquire);
    const std::size_t free_slots = capacity_ - (back - front);
    const std::size_t slots_nb = std::min(n, free_slots);
    if (slots_nb == 0)
        return 0;

    const std::size_t idx = back & mask_;
    const std::size_t first_part_size = std::min(slots_nb, capacity_ - idx);
    const std::size_t second_part_size = slots_nb - first_part_size;
    std::size_t dim = 0;
    ((std::memcpy(&data_[dim++][idx], ptrs, first_part_size * sizeof(T))), ...);

    if (second_part_size > 0)
    {
        dim = 0;
        ((std::memcpy(data_[dim++].get(), ptrs + first_part_size, second_part_size * sizeof(T))), ...);
    }

    back_.store(back + slots_nb, std::memory_order_release);
    return slots_nb;
}

template <typename T, std::size_t D>
template <typename... Ptrs>
std::size_t SPSCVectorCircularBuffer<T, D>::pop_many(const std::size_t n, Ptrs... ptrs) noexcept
{
    static_assert(sizeof...(ptrs) == D, "pop_many() requires exactly D pointers");
    if (n == 0)
        return 0;

    if (((ptrs == nullptr) || ...))
        return 0;

    std::size_t front = front_.load(std::memory_order_relaxed);
    const std::size_t back = back_.load(std::memory_order_acquire);
    const std::size_t available = back - front;
    const std::size_t slots_nb = std::min(n, available);
    if (slots_nb == 0)
        return 0;

    const std::size_t idx = front & mask_;
    const std::size_t first_part_size = std::min(slots_nb, capacity_ - idx);
    const std::size_t second_part_size = slots_nb - first_part_size;
    std::size_t dim = 0;
    ((std::memcpy(ptrs, &data_[dim++][idx], first_part_size * sizeof(T))), ...);

    if (second_part_size > 0)
    {
        dim = 0;
        ((std::memcpy(ptrs + first_part_size, data_[dim++].get(), second_part_size * sizeof(T))), ...);
    }

    front_.store(front + slots_nb, std::memory_order_release);
    return slots_nb;
}

// Explicit instantiation for the type currently used by the executable.
// INT
template class SPSCVectorCircularBuffer<int, 3>;
template bool SPSCVectorCircularBuffer<int, 3>::push<int, int, int>(int, int, int) noexcept;
template bool SPSCVectorCircularBuffer<int, 3>::pop<int *, int *, int *>(int *, int *, int *) noexcept;
template std::size_t SPSCVectorCircularBuffer<int, 3>::push_many<int *, int *, int *>(std::size_t, int *, int *, int *) noexcept;
template std::size_t SPSCVectorCircularBuffer<int, 3>::pop_many<int *, int *, int *>(std::size_t, int *, int *, int *) noexcept;

// DOUBLE
template class SPSCVectorCircularBuffer<double, 3>;
template bool SPSCVectorCircularBuffer<double, 3>::push<double, double, double>(double, double, double) noexcept;
template bool SPSCVectorCircularBuffer<double, 3>::pop<double *, double *, double *>(double *, double *, double *) noexcept;
template std::size_t SPSCVectorCircularBuffer<double, 3>::push_many<double *, double *, double *>(std::size_t, double *, double *, double *) noexcept;
template std::size_t SPSCVectorCircularBuffer<double, 3>::pop_many<double *, double *, double *>(std::size_t, double *, double *, double *) noexcept;
