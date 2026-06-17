#include "HammingWindow.hpp"

HammingWindow::HammingWindow(const std::size_t n) : WindowBase(n) { calc(); }

void HammingWindow::calc()
{
    constexpr double a0 = 25.0 / 46.0;
    constexpr double a1 = -21.0 / 46.0;
    const double DEN = static_cast<double>(window_data_.size()) - 1.0;
    for (std::size_t i = 0; i < window_data_.size(); ++i)
        window_data_[i] = a0 + a1 * std::cos(PI2 * static_cast<double>(i) / DEN);
}