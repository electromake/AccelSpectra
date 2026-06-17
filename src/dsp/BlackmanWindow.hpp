#pragma once

#include "WindowBase.hpp"

class BlackmanWindow : public WindowBase
{
private:
    void calc() override;

public:
    BlackmanWindow(const std::size_t n);
    ~BlackmanWindow() = default;
};
