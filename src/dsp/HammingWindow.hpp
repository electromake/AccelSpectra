#pragma once
#include "WindowBase.hpp"

class HammingWindow : public WindowBase
{
private:
    void calc() override;

public:
    HammingWindow(const std::size_t n);
    ~HammingWindow() = default;
};
