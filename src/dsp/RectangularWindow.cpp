#include "RectangularWindow.hpp"

RectangularWindow::RectangularWindow(const std::size_t n) : WindowBase(n) { calc(); }

void RectangularWindow::calc()
{
    for (std::size_t i = 0; i < window_data_.size(); ++i)
        window_data_[i] = 1.0;
}
