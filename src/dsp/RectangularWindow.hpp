#pragma once
#include "WindowBase.hpp"

class RectangularWindow : public WindowBase
{
private:
    void calc() override;

public:
    RectangularWindow(const std::size_t n);
    ~RectangularWindow() = default;
};


