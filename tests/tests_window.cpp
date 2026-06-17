#include <gtest/gtest.h>

#include <algorithm>

#include "BlackmanWindow.hpp"
#include "HammingWindow.hpp"
#include "HannWindow.hpp"
#include "RectangularWindow.hpp"
#include "SignalWindow.hpp"

namespace
{
SignalWindow<double> ones(const std::size_t size)
{
    SignalWindow<double> signal(size);
    std::fill(signal.data(), signal.data() + signal.size(), 1.0);
    return signal;
}
}

TEST(Window, RejectsInvalidLength)
{
    EXPECT_THROW(RectangularWindow(1), std::invalid_argument);

    RectangularWindow window(2);
    EXPECT_THROW(window.resize(1), std::invalid_argument);
}

TEST(Window, ApplyRejectsSignalSizeMismatch)
{
    RectangularWindow window(4);
    SignalWindow<double> signal(3);

    EXPECT_THROW(window.apply(signal), std::length_error);
}

TEST(Window, RectangularWindowLeavesSignalUnchanged)
{
    RectangularWindow window(4);
    SignalWindow<double> signal(4);
    for (std::size_t i = 0; i < signal.size(); ++i)
        signal.data()[i] = static_cast<double>(i + 1);

    window.apply(signal);

    for (std::size_t i = 0; i < signal.size(); ++i)
        EXPECT_DOUBLE_EQ(signal.data()[i], static_cast<double>(i + 1));
}

TEST(Window, HannWindowAppliesExpectedCoefficients)
{
    HannWindow window(4);
    SignalWindow<double> signal = ones(4);

    window.apply(signal);

    EXPECT_NEAR(signal.data()[0], 0.0, 1e-12);
    EXPECT_NEAR(signal.data()[1], 0.75, 1e-12);
    EXPECT_NEAR(signal.data()[2], 0.75, 1e-12);
    EXPECT_NEAR(signal.data()[3], 0.0, 1e-12);
}

TEST(Window, HammingWindowAppliesExpectedCoefficients)
{
    HammingWindow window(4);
    SignalWindow<double> signal = ones(4);

    window.apply(signal);

    constexpr double edge = 4.0 / 46.0;
    constexpr double middle = 35.5 / 46.0;
    EXPECT_NEAR(signal.data()[0], edge, 1e-12);
    EXPECT_NEAR(signal.data()[1], middle, 1e-12);
    EXPECT_NEAR(signal.data()[2], middle, 1e-12);
    EXPECT_NEAR(signal.data()[3], edge, 1e-12);
}

TEST(Window, BlackmanWindowAppliesExpectedCoefficients)
{
    BlackmanWindow window(5);
    SignalWindow<double> signal = ones(5);

    window.apply(signal);

    constexpr double edge = 128.0 / 18608.0;
    EXPECT_NEAR(signal.data()[0], edge, 1e-12);
    EXPECT_NEAR(signal.data()[2], 1.0, 1e-12);
    EXPECT_NEAR(signal.data()[4], edge, 1e-12);
}

TEST(Window, ResizeRecalculatesCoefficients)
{
    HannWindow window(4);
    window.resize(5);
    SignalWindow<double> signal = ones(5);

    window.apply(signal);

    EXPECT_NEAR(signal.data()[0], 0.0, 1e-12);
    EXPECT_NEAR(signal.data()[1], 0.5, 1e-12);
    EXPECT_NEAR(signal.data()[2], 1.0, 1e-12);
    EXPECT_NEAR(signal.data()[3], 0.5, 1e-12);
    EXPECT_NEAR(signal.data()[4], 0.0, 1e-12);
}
