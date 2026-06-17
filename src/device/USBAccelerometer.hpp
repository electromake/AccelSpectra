#pragma once
#include <QString>
#include <QVector>
#include <QPair>
#include <optional>

class USBAccelerometer
{
public:
    USBAccelerometer() = default;
    ~USBAccelerometer() = default;

    enum class SamplingFrequency : quint64
    {
        FREQ_3200 = 0,
        FREQ_1600 = 1,
        FREQ_800 = 2,
        FREQ_400 = 3,
        FREQ_200 = 4,
        FREQ_100 = 5,
        FREQ_50 = 6,
        FREQ_25 = 7,
        FREQ_12_5 = 8,
        FREQ_6_25 = 9,
        FREQ_3_13 = 10,
        FREQ_1_56 = 11,
        FREQ_0_78 = 12,
        FREQ_0_39 = 13,
        FREQ_0_2 = 14,
        FREQ_0_1 = 15
    };

    enum class Range : quint64
    {
        RANGE_2 = 2,
        RANGE_4 = 4,
        RANGE_8 = 8,
        RANGE_16 = 16
    };

    enum class RunningState : quint64
    {
        STOPPED = 0,
        STARTED = 1
    };

    static const QVector<QPair<USBAccelerometer::SamplingFrequency, QString>> &frequencyLabels();
    static QPair<USBAccelerometer::SamplingFrequency, QString> frequencyLabel(const quint64 index);
    static std::optional<USBAccelerometer::SamplingFrequency> samplingFrequencyFromValue(const quint64 value);
    static const QString frequencyCommand(const USBAccelerometer::SamplingFrequency sampling_frequency_enum);

    static const QVector<QPair<USBAccelerometer::Range, QString>> &rangeLabels();
    static QPair<USBAccelerometer::Range, QString> rangeLabel(const quint64 index);
    static std::optional<USBAccelerometer::Range> rangeFromValue(const quint64 value);
    static const QString rangeCommand(const USBAccelerometer::Range range_enum);

    static std::optional<USBAccelerometer::RunningState> runningStateFromValue(const quint64 value);
    static const  QString runningStateCommand(const USBAccelerometer::RunningState running_state_enum);

    static const QVector<double> &frequencyValues();
    static double frequencyValue(const quint64 index);
    static double frequencyValue(const USBAccelerometer::SamplingFrequency sampling_frequency_enum);
};
