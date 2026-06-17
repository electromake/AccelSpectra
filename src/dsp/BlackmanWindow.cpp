#include "BlackmanWindow.hpp"

BlackmanWindow::BlackmanWindow(const std::size_t n) : WindowBase(n) { calc(); }

void BlackmanWindow::calc()
{
    constexpr double a0 = 7938.0 / 18608.0;
    constexpr double a1 = 9240.0 / 18608.0;
    constexpr double a2 = 1430.0 / 18608.0;
    const double DEN = static_cast<double>(window_data_.size()) - 1.0;
    const double PI2_DEN = PI2 / DEN;
    const double PI4_DEN = PI4 / DEN;
    for (std::size_t i = 0; i < window_data_.size(); ++i)
    {
        const double n = static_cast<double>(i);
        window_data_[i] = a0 - a1 * std::cos(PI2_DEN * n) + a2 * std::cos(PI4_DEN * n);
    }
}
