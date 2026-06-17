#include "SignalWindow.hpp"

#include <numeric>

template <typename T>
SignalWindow<T>::SignalWindow(const std::size_t size) : data_(size) {}

template <typename T>
std::size_t SignalWindow<T>::size() const { return data_.size(); }

template <typename T>
void SignalWindow<T>::resize(const std::size_t size)
{
    if (size == data_.size())
        return;

    data_.resize(size);
}

template <typename T>
T *SignalWindow<T>::data() { return data_.data(); }

template <typename T>
const T *SignalWindow<T>::data() const { return data_.data(); }

template <typename T>
void SignalWindow<T>::removeDC()
{
    if (data_.size() == 0)
        return;
    const long double acc = std::accumulate(data_.begin(), data_.end(), 0.0L);
    const T mean = static_cast<T>(acc / static_cast<long double>(data_.size()));
    for (std::size_t i = 0; i < data_.size(); i++)
        data_[i] -= mean;
}

template <typename T>
void SignalWindow<T>::scale(const T scaling_factor)
{
    for (std::size_t i = 0; i < data_.size(); i++)
        data_[i] *= scaling_factor;
}

template class SignalWindow<double>;
template class SignalWindow<float>;
