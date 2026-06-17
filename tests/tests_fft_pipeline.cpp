#include <cmath>
#include <stdexcept>

#include <gtest/gtest.h>

#include "FFTPipeline.hpp"

namespace
{
constexpr double kPi = 3.14159265358979323846;
}

TEST(FFTPipeline, CalcProducesOnlyDcForConstantSignal)
{
    constexpr std::size_t n = 8;
    SignalWindow<double> window(n);
    for (std::size_t i = 0; i < n; ++i)
        window.data()[i] = 1.0;

    Spectrum<double> spectrum(n / 2 + 1);
    FFTPipeline pipeline;

    pipeline.create_plan(window, spectrum);
    pipeline.calc(window, spectrum);

    ASSERT_EQ(spectrum.size(), n / 2 + 1);
    EXPECT_NEAR(spectrum.data()[0].real(), static_cast<double>(n), 1e-12);
    EXPECT_NEAR(spectrum.data()[0].imag(), 0.0, 1e-12);
    for (std::size_t k = 1; k < spectrum.size(); ++k)
    {
        EXPECT_NEAR(spectrum.data()[k].real(), 0.0, 1e-12);
        EXPECT_NEAR(spectrum.data()[k].imag(), 0.0, 1e-12);
    }
}

TEST(FFTPipeline, CalcProducesExpectedBinForCosine)
{
    constexpr std::size_t n = 8;
    SignalWindow<double> window(n);
    for (std::size_t i = 0; i < n; ++i)
        window.data()[i] = std::cos(2.0 * kPi * static_cast<double>(i) / static_cast<double>(n));

    Spectrum<double> spectrum(n / 2 + 1);
    FFTPipeline pipeline;

    pipeline.create_plan(window, spectrum);
    pipeline.calc(window, spectrum);

    EXPECT_NEAR(spectrum.data()[0].real(), 0.0, 1e-12);
    EXPECT_NEAR(spectrum.data()[0].imag(), 0.0, 1e-12);
    EXPECT_NEAR(spectrum.data()[1].real(), static_cast<double>(n) / 2.0, 1e-12);
    EXPECT_NEAR(spectrum.data()[1].imag(), 0.0, 1e-12);
    for (std::size_t k = 2; k < spectrum.size(); ++k)
    {
        EXPECT_NEAR(spectrum.data()[k].real(), 0.0, 1e-12);
        EXPECT_NEAR(spectrum.data()[k].imag(), 0.0, 1e-12);
    }
}

TEST(FFTPipeline, CreatePlanThrowsOnSpectrumSizeMismatch)
{
    SignalWindow<double> window(8);
    Spectrum<double> spectrum_bad(8);
    FFTPipeline pipeline;

    EXPECT_THROW(pipeline.create_plan(window, spectrum_bad), std::invalid_argument);
}

TEST(FFTPipeline, CalcThrowsIfPlanNotCreated)
{
    SignalWindow<double> window(8);
    Spectrum<double> spectrum(8 / 2 + 1);
    FFTPipeline pipeline;

    EXPECT_THROW(pipeline.calc(window, spectrum), std::logic_error);
}

TEST(FFTPipeline, CalcThrowsWhenSignalSizeDiffersFromPlan)
{
    SignalWindow<double> window_planned(8);
    Spectrum<double> spectrum(8 / 2 + 1);
    FFTPipeline pipeline;
    pipeline.create_plan(window_planned, spectrum);

    SignalWindow<double> window_other_size(16);
    Spectrum<double> spectrum_for_other_size(16 / 2 + 1);

    EXPECT_THROW(pipeline.calc(window_other_size, spectrum_for_other_size), std::invalid_argument);
}

TEST(FFTPipeline, CalcThrowsWhenSpectrumSizeDiffersFromPlan)
{
    SignalWindow<double> window(8);
    Spectrum<double> spectrum_planned(8 / 2 + 1);
    FFTPipeline pipeline;
    pipeline.create_plan(window, spectrum_planned);

    Spectrum<double> spectrum_wrong_size(8);

    EXPECT_THROW(pipeline.calc(window, spectrum_wrong_size), std::invalid_argument);
}

TEST(FFTPipeline, CanRecreatePlanAfterResize)
{
    SignalWindow<double> window(8);
    Spectrum<double> spectrum(8 / 2 + 1);
    FFTPipeline pipeline;
    pipeline.create_plan(window, spectrum);

    SignalWindow<double> resized_window(16);
    Spectrum<double> resized_spectrum(16 / 2 + 1);
    for (std::size_t i = 0; i < resized_window.size(); ++i)
        resized_window.data()[i] = 1.0;

    pipeline.create_plan(resized_window, resized_spectrum);
    EXPECT_NO_THROW(pipeline.calc(resized_window, resized_spectrum));

    EXPECT_NEAR(resized_spectrum.data()[0].real(), 16.0, 1e-12);
    EXPECT_NEAR(resized_spectrum.data()[0].imag(), 0.0, 1e-12);
    for (std::size_t k = 1; k < resized_spectrum.size(); ++k)
    {
        EXPECT_NEAR(resized_spectrum.data()[k].real(), 0.0, 1e-12);
        EXPECT_NEAR(resized_spectrum.data()[k].imag(), 0.0, 1e-12);
    }
}
