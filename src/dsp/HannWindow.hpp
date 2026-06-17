#pragma once

#include "WindowBase.hpp"

class HannWindow : public WindowBase
{
private:
    void calc() override;

public:
    HannWindow(const std::size_t n);
    ~HannWindow() = default;
};
