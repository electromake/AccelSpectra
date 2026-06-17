#include "WindowBase.hpp"

WindowBase::WindowBase(const std::size_t n) : window_data_(n)
{
    if (n < 2)
        throw std::invalid_argument("Window length must be greater than one.");
}

std::size_t WindowBase::size() const { return window_data_.size(); }

void WindowBase::resize(const std::size_t n)
{
    if (n < 2)
        throw std::invalid_argument("Window length must be greater than one.");
    window_data_.resize(n);
    calc();
}

void WindowBase::apply(SignalWindow<double> &sw) const
{
    if (sw.size() != window_data_.size())
        throw std::length_error("Signal and window have different sizes.");
    double *sw_data = sw.data();
    for (std::size_t i = 0; i < window_data_.size(); ++i)
        sw_data[i] *= window_data_[i];
}