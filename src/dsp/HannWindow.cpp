#include "HannWindow.hpp"

HannWindow::HannWindow(const std::size_t n) : WindowBase(n) { calc(); }

void HannWindow::calc()
{
    const double DEN = static_cast<double>(window_data_.size()) - 1.0;
    for (std::size_t i = 0; i < window_data_.size(); ++i)
        window_data_[i] = 0.5 * (1.0 - std::cos(PI2 * static_cast<double>(i) / DEN));
}