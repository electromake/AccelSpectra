#include <gtest/gtest.h>

#include <vector>

#include <QMetaObject>

// These tests intentionally inject invalid internal state to verify defensive
// guards that cannot be reached through the validated public API.
#define private public
#include "AppController.hpp"
#undef private
#include "RectangularWindow.hpp"

TEST(AppController, ConstructorInitializesDefaultState)
{
    AppController controller(nullptr, false);

    EXPECT_EQ(controller.deviceSamplingFrequency(), USBACC_INIT_FREQUENCY_ENUM);
    EXPECT_EQ(controller.deviceRange(), USBACC_INIT_RANGE_ENUM);
    EXPECT_EQ(controller.deviceRunningState(), USBACC_INIT_RUNNING_STATE);
    EXPECT_EQ(controller.windowType(), WINDOW_TYPE_ENUM);
    EXPECT_EQ(controller.windowSize(), WINDOW_INIT_SIZE_ENUM);
    EXPECT_EQ(controller.windowHopping(), WINDOW_INIT_HOPPING_ENUM);
    EXPECT_EQ(controller.hoppingSamples(), DSP::hoppingSamples(WINDOW_INIT_SIZE_ENUM, WINDOW_INIT_HOPPING_ENUM));
    EXPECT_EQ(controller.window().size(), WINDOW_INIT_SIZE);
    EXPECT_EQ(controller.spectrumX().size(), SPECTRUM_INIT_SIZE);
    EXPECT_EQ(controller.spectrumY().size(), SPECTRUM_INIT_SIZE);
    EXPECT_EQ(controller.spectrumZ().size(), SPECTRUM_INIT_SIZE);
}

TEST(AppController, WindowHoppingChangedUpdatesStateAndEmitsSampleCount)
{
    AppController controller(nullptr, false);
    quint64 emitted_hopping = 0;
    int signal_count = 0;
    QObject::connect(&controller, &AppController::hoppingChanged,
                     [&emitted_hopping, &signal_count](const quint64 length)
                     {
                         emitted_hopping = length;
                         ++signal_count;
                     });

    controller.windowHoppingChanged(DSP::WindowHopping::HOP_75_PERCENT);

    EXPECT_EQ(controller.windowHopping(), DSP::WindowHopping::HOP_75_PERCENT);
    EXPECT_EQ(controller.hoppingSamples(), DSP::hoppingSamples(WINDOW_INIT_SIZE_ENUM,
                                                              DSP::WindowHopping::HOP_75_PERCENT));
    EXPECT_EQ(emitted_hopping, controller.hoppingSamples());
    EXPECT_EQ(signal_count, 1);
}

TEST(AppController, RejectsInvalidConfigurationValuesBeforeStateChanges)
{
    AppController controller(nullptr, false);
    const auto original_frequency = controller.deviceSamplingFrequency();
    const auto original_range = controller.deviceRange();
    const auto original_window_type = controller.windowType();
    const auto original_window_size = controller.windowSize();
    const auto original_window_hopping = controller.windowHopping();
    const auto original_hopping_samples = controller.hoppingSamples();
    int command_count = 0;
    int hopping_signal_count = 0;
    QObject::connect(&controller, &AppController::sendToSerial,
                     [&command_count](const QByteArray &)
                     {
                         ++command_count;
                     });
    QObject::connect(&controller, &AppController::hoppingChanged,
                     [&hopping_signal_count](const quint64)
                     {
                         ++hopping_signal_count;
                     });

    EXPECT_THROW(controller.deviceFrequencyChanged(static_cast<USBAccelerometer::SamplingFrequency>(999)),
                 std::invalid_argument);
    EXPECT_THROW(controller.deviceRangeChanged(static_cast<USBAccelerometer::Range>(999)),
                 std::invalid_argument);
    EXPECT_THROW(controller.setDeviceRunningState(static_cast<USBAccelerometer::RunningState>(999)),
                 std::invalid_argument);
    EXPECT_THROW(controller.windowTypeChanged(static_cast<DSP::WindowType>(999)),
                 std::invalid_argument);
    EXPECT_THROW(controller.windowSizeChanged(static_cast<DSP::WindowSize>(999)),
                 std::invalid_argument);
    EXPECT_THROW(controller.windowHoppingChanged(static_cast<DSP::WindowHopping>(999)),
                 std::invalid_argument);

    EXPECT_EQ(controller.deviceSamplingFrequency(), original_frequency);
    EXPECT_EQ(controller.deviceRange(), original_range);
    EXPECT_EQ(controller.deviceRunningState(), USBACC_INIT_RUNNING_STATE);
    EXPECT_EQ(controller.windowType(), original_window_type);
    EXPECT_EQ(controller.windowSize(), original_window_size);
    EXPECT_EQ(controller.windowHopping(), original_window_hopping);
    EXPECT_EQ(controller.hoppingSamples(), original_hopping_samples);
    EXPECT_EQ(command_count, 0);
    EXPECT_EQ(hopping_signal_count, 0);
}

TEST(AppController, UpdateHoppingRejectsUnknownHoppingValue)
{
    AppController controller(nullptr, false);
    const std::size_t original_hopping = controller.hoppingSamples();
    int signal_count = 0;
    QObject::connect(&controller, &AppController::hoppingChanged,
                     [&signal_count](const quint64)
                     {
                         ++signal_count;
                     });

    controller.dspConfig_.windowHopping = static_cast<DSP::WindowHopping>(200);
    EXPECT_THROW(controller.updateHopping(), std::invalid_argument);

    EXPECT_EQ(controller.hoppingSamples(), original_hopping);
    EXPECT_EQ(signal_count, 0);
}

TEST(AppController, CalcSpectrumReturnsWithoutEmittingWhenHoppingExceedsWindowSize)
{
    AppController controller(nullptr, false);
    const std::size_t invalid_hopping = WINDOW_INIT_SIZE + 1;
    std::vector<double> xs(invalid_hopping, 1.0);
    std::vector<double> ys(invalid_hopping, 2.0);
    std::vector<double> zs(invalid_hopping, 3.0);
    int signal_count = 0;
    QObject::connect(&controller, &AppController::spectrumReady,
                     [&signal_count]()
                     {
                         ++signal_count;
                     });

    ASSERT_EQ(controller.vcb_.push_many(invalid_hopping, xs.data(), ys.data(), zs.data()), invalid_hopping);
    controller.hoppingSamples_ = invalid_hopping;

    ASSERT_TRUE(QMetaObject::invokeMethod(&controller, "calcSpectrum", Qt::DirectConnection));

    EXPECT_EQ(signal_count, 0);
    EXPECT_EQ(controller.vcb_.size(), invalid_hopping);
}

TEST(AppController, CalcSpectrumReturnsWithoutEmittingWhenSamplesAreInsufficient)
{
    AppController controller(nullptr, false);
    const std::size_t partial_samples = controller.hoppingSamples() / 2;
    std::vector<double> xs(partial_samples, 1.0);
    std::vector<double> ys(partial_samples, 2.0);
    std::vector<double> zs(partial_samples, 3.0);
    int signal_count = 0;
    QObject::connect(&controller, &AppController::spectrumReady,
                     [&signal_count]()
                     {
                         ++signal_count;
                     });

    ASSERT_EQ(controller.vcb_.push_many(partial_samples, xs.data(), ys.data(), zs.data()), partial_samples);
    ASSERT_TRUE(QMetaObject::invokeMethod(&controller, "calcSpectrum", Qt::DirectConnection));

    EXPECT_EQ(signal_count, 0);
    EXPECT_EQ(controller.vcb_.size(), partial_samples);
}

TEST(AppController, WindowSizeChangedResizesSpectrumWindowAndHopping)
{
    AppController controller(nullptr, false);
    quint64 emitted_hopping = 0;
    QObject::connect(&controller, &AppController::hoppingChanged,
                     [&emitted_hopping](const quint64 length)
                     {
                         emitted_hopping = length;
                     });

    controller.windowSizeChanged(DSP::WindowSize::SIZE_256);

    EXPECT_EQ(controller.windowSize(), DSP::WindowSize::SIZE_256);
    EXPECT_EQ(controller.window().size(), 256U);
    EXPECT_EQ(controller.spectrumX().size(), 129U);
    EXPECT_EQ(controller.spectrumY().size(), 129U);
    EXPECT_EQ(controller.spectrumZ().size(), 129U);
    EXPECT_EQ(controller.hoppingSamples(), DSP::hoppingSamples(DSP::WindowSize::SIZE_256,
                                                              WINDOW_INIT_HOPPING_ENUM));
    EXPECT_EQ(emitted_hopping, controller.hoppingSamples());
}

TEST(AppController, WindowTypeChangedReplacesWindowImplementation)
{
    AppController controller(nullptr, false);

    controller.windowTypeChanged(DSP::WindowType::Rectangular);

    EXPECT_EQ(controller.windowType(), DSP::WindowType::Rectangular);
    EXPECT_NE(dynamic_cast<const RectangularWindow *>(&controller.window()), nullptr);
    EXPECT_EQ(controller.window().size(), WINDOW_INIT_SIZE);
}

TEST(AppController, WindowConfigurationChangesWhileSamplesAreBuffered)
{
    AppController controller(nullptr, false);
    std::vector<double> initial_xs(10, 1.0);
    std::vector<double> initial_ys(10, 2.0);
    std::vector<double> initial_zs(10, 3.0);
    ASSERT_EQ(controller.vcb_.push_many(initial_xs.size(), initial_xs.data(), initial_ys.data(), initial_zs.data()),
              initial_xs.size());

    controller.windowSizeChanged(DSP::WindowSize::SIZE_256);
    controller.windowHoppingChanged(DSP::WindowHopping::HOP_50_PERCENT);
    controller.windowTypeChanged(DSP::WindowType::Rectangular);

    const std::size_t needed_samples = controller.hoppingSamples() - controller.vcb_.size();
    std::vector<double> xs(needed_samples, 4.0);
    std::vector<double> ys(needed_samples, 5.0);
    std::vector<double> zs(needed_samples, 6.0);
    int signal_count = 0;
    QObject::connect(&controller, &AppController::spectrumReady,
                     [&signal_count]()
                     {
                         ++signal_count;
                     });

    ASSERT_EQ(controller.vcb_.push_many(needed_samples, xs.data(), ys.data(), zs.data()), needed_samples);
    ASSERT_TRUE(QMetaObject::invokeMethod(&controller, "calcSpectrum", Qt::DirectConnection));

    EXPECT_EQ(signal_count, 1);
    EXPECT_EQ(controller.windowSize(), DSP::WindowSize::SIZE_256);
    EXPECT_EQ(controller.windowHopping(), DSP::WindowHopping::HOP_50_PERCENT);
    EXPECT_EQ(controller.windowType(), DSP::WindowType::Rectangular);
    EXPECT_EQ(controller.spectrumX().size(), 129U);
    EXPECT_EQ(controller.spectrumY().size(), 129U);
    EXPECT_EQ(controller.spectrumZ().size(), 129U);
}

TEST(AppController, DeviceChangesEmitCommands)
{
    AppController controller(nullptr, false);
    std::vector<QByteArray> commands;
    QObject::connect(&controller, &AppController::sendToSerial,
                     [&commands](const QByteArray &command)
                     {
                         commands.push_back(command);
                     });

    controller.deviceFrequencyChanged(USBAccelerometer::SamplingFrequency::FREQ_800);
    controller.deviceRangeChanged(USBAccelerometer::Range::RANGE_8);
    controller.setDeviceRunningState(USBAccelerometer::RunningState::STOPPED);

    ASSERT_EQ(commands.size(), 3U);
    EXPECT_EQ(commands[0], QByteArray("FREQ 800"));
    EXPECT_EQ(commands[1], QByteArray("RANGE 8"));
    EXPECT_EQ(commands[2], QByteArray("STOP"));
}

TEST(USBAccelerometer, CommandBuildersRejectInvalidEnumValues)
{
    EXPECT_THROW(USBAccelerometer::frequencyCommand(static_cast<USBAccelerometer::SamplingFrequency>(999)),
                 std::invalid_argument);
    EXPECT_THROW(USBAccelerometer::rangeCommand(static_cast<USBAccelerometer::Range>(999)),
                 std::invalid_argument);
    EXPECT_THROW(USBAccelerometer::runningStateCommand(static_cast<USBAccelerometer::RunningState>(999)),
                 std::invalid_argument);
}

TEST(USBAccelerometer, EnumValueConversionsValidateKnownValues)
{
    EXPECT_EQ(USBAccelerometer::samplingFrequencyFromValue(2),
              USBAccelerometer::SamplingFrequency::FREQ_800);
    EXPECT_EQ(USBAccelerometer::rangeFromValue(8),
              USBAccelerometer::Range::RANGE_8);
    EXPECT_EQ(USBAccelerometer::runningStateFromValue(1),
              USBAccelerometer::RunningState::STARTED);

    EXPECT_FALSE(USBAccelerometer::samplingFrequencyFromValue(999));
    EXPECT_FALSE(USBAccelerometer::rangeFromValue(999));
    EXPECT_FALSE(USBAccelerometer::runningStateFromValue(999));
    EXPECT_THROW(USBAccelerometer::frequencyValue(static_cast<USBAccelerometer::SamplingFrequency>(999)),
                 std::invalid_argument);
}

TEST(DSP, EnumValueConversionsValidateKnownValues)
{
    EXPECT_EQ(DSP::windowTypeFromValue(1),
              DSP::WindowType::Hamming);
    EXPECT_EQ(DSP::windowSizeFromValue(1024),
              DSP::WindowSize::SIZE_1024);
    EXPECT_EQ(DSP::windowHoppingFromValue(75),
              DSP::WindowHopping::HOP_75_PERCENT);

    EXPECT_FALSE(DSP::windowTypeFromValue(999));
    EXPECT_FALSE(DSP::windowSizeFromValue(999));
    EXPECT_FALSE(DSP::windowHoppingFromValue(999));
    EXPECT_EQ(DSP::hoppingSize(0).first, DSP::WindowHopping::HOP_25_PERCENT);
}

TEST(Config, ConstructorsRejectInvalidValues)
{
    EXPECT_NO_THROW(DeviceConfig(USBACC_INIT_FREQUENCY_ENUM,
                                 USBACC_INIT_RANGE_ENUM,
                                 USBACC_INIT_RUNNING_STATE));
    EXPECT_NO_THROW(DspConfig(WINDOW_TYPE_ENUM,
                              WINDOW_INIT_SIZE_ENUM,
                              WINDOW_INIT_HOPPING_ENUM));

    EXPECT_THROW(DeviceConfig(static_cast<USBAccelerometer::SamplingFrequency>(999),
                              USBACC_INIT_RANGE_ENUM,
                              USBACC_INIT_RUNNING_STATE),
                 std::invalid_argument);
    EXPECT_THROW(DeviceConfig(USBACC_INIT_FREQUENCY_ENUM,
                              static_cast<USBAccelerometer::Range>(999),
                              USBACC_INIT_RUNNING_STATE),
                 std::invalid_argument);
    EXPECT_THROW(DeviceConfig(USBACC_INIT_FREQUENCY_ENUM,
                              USBACC_INIT_RANGE_ENUM,
                              static_cast<USBAccelerometer::RunningState>(999)),
                 std::invalid_argument);

    EXPECT_THROW(DspConfig(static_cast<DSP::WindowType>(999),
                           WINDOW_INIT_SIZE_ENUM,
                           WINDOW_INIT_HOPPING_ENUM),
                 std::invalid_argument);
    EXPECT_THROW(DspConfig(WINDOW_TYPE_ENUM,
                           static_cast<DSP::WindowSize>(999),
                           WINDOW_INIT_HOPPING_ENUM),
                 std::invalid_argument);
    EXPECT_THROW(DspConfig(WINDOW_TYPE_ENUM,
                           WINDOW_INIT_SIZE_ENUM,
                           static_cast<DSP::WindowHopping>(999)),
                 std::invalid_argument);
}
