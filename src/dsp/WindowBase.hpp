#pragma once

#include <cmath>
#include <stdexcept>
#include <vector>

#include "SignalWindow.hpp"

class WindowBase
{
protected:
    const double PI2 = 2 * 3.14159265358979323846;
    const double PI4 = 4 * 3.14159265358979323846;
    std::vector<double> window_data_;
    virtual void calc() = 0;

public:
    WindowBase(const std::size_t n);
    WindowBase() = delete;
    virtual ~WindowBase() = default;
    std::size_t size() const;
    void resize(const std::size_t n);
    void apply(SignalWindow<double> &sw) const;
};
