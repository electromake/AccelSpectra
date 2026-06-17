#include "USBAccelerometer.hpp"

#include <stdexcept>

const QString USBAccelerometer::frequencyCommand(const USBAccelerometer::SamplingFrequency sampling_frequency_enum)
{
        switch (sampling_frequency_enum)
        {
        case USBAccelerometer::SamplingFrequency::FREQ_3200:
                return "FREQ 3200";
                break;
        case USBAccelerometer::SamplingFrequency::FREQ_1600:
                return "FREQ 1600";
                break;
        case USBAccelerometer::SamplingFrequency::FREQ_800:
                return "FREQ 800";
                break;
        case USBAccelerometer::SamplingFrequency::FREQ_400:
                return "FREQ 400";
                break;
        case USBAccelerometer::SamplingFrequency::FREQ_200:
                return "FREQ 200";
                break;
        case USBAccelerometer::SamplingFrequency::FREQ_100:
                return "FREQ 100";
                break;
        case USBAccelerometer::SamplingFrequency::FREQ_50:
                return "FREQ 50";
                break;
        case USBAccelerometer::SamplingFrequency::FREQ_25:
                return "FREQ 25";
                break;
        case USBAccelerometer::SamplingFrequency::FREQ_12_5:
                return "FREQ 12.5";
                break;
        case USBAccelerometer::SamplingFrequency::FREQ_6_25:
                return "FREQ 6.25";
                break;
        case USBAccelerometer::SamplingFrequency::FREQ_3_13:
                return "FREQ 3.13";
                break;
        case USBAccelerometer::SamplingFrequency::FREQ_1_56:
                return "FREQ 1.56";
                break;
        case USBAccelerometer::SamplingFrequency::FREQ_0_78:
                return "FREQ 0.78";
                break;
        case USBAccelerometer::SamplingFrequency::FREQ_0_39:
                return "FREQ 0.39";
                break;
        case USBAccelerometer::SamplingFrequency::FREQ_0_2:
                return "FREQ 0.20";
                break;
        case USBAccelerometer::SamplingFrequency::FREQ_0_1:
                return "FREQ 0.10";
                break;
        default:
                throw std::invalid_argument("Unknown sampling frequency.");
                break;
        }
}

const QVector<QPair<USBAccelerometer::SamplingFrequency, QString>> &USBAccelerometer::frequencyLabels()
{
        static const QVector<QPair<USBAccelerometer::SamplingFrequency, QString>> freq_pairs =
            {qMakePair(USBAccelerometer::SamplingFrequency::FREQ_3200, "3200 Hz"),
             qMakePair(USBAccelerometer::SamplingFrequency::FREQ_1600, "1600 Hz"),
             qMakePair(USBAccelerometer::SamplingFrequency::FREQ_800, "800 Hz"),
             qMakePair(USBAccelerometer::SamplingFrequency::FREQ_400, "400 Hz"),
             qMakePair(USBAccelerometer::SamplingFrequency::FREQ_200, "200 Hz"),
             qMakePair(USBAccelerometer::SamplingFrequency::FREQ_100, "100 Hz"),
             qMakePair(USBAccelerometer::SamplingFrequency::FREQ_50, "50 Hz"),
             qMakePair(USBAccelerometer::SamplingFrequency::FREQ_25, "25 Hz"),
             qMakePair(USBAccelerometer::SamplingFrequency::FREQ_12_5, "12.5 Hz"),
             qMakePair(USBAccelerometer::SamplingFrequency::FREQ_6_25, "6.25 Hz"),
             qMakePair(USBAccelerometer::SamplingFrequency::FREQ_3_13, "3.13 Hz"),
             qMakePair(USBAccelerometer::SamplingFrequency::FREQ_1_56, "1.56 Hz"),
             qMakePair(USBAccelerometer::SamplingFrequency::FREQ_0_78, "0.78 Hz"),
             qMakePair(USBAccelerometer::SamplingFrequency::FREQ_0_39, "0.39 Hz"),
             qMakePair(USBAccelerometer::SamplingFrequency::FREQ_0_2, "0.2 Hz"),
             qMakePair(USBAccelerometer::SamplingFrequency::FREQ_0_1, "0.1 Hz")};
        return freq_pairs;
}

QPair<USBAccelerometer::SamplingFrequency, QString> USBAccelerometer::frequencyLabel(const quint64 index)
{
        const QVector<QPair<USBAccelerometer::SamplingFrequency, QString>> &freq_commands = USBAccelerometer::frequencyLabels();
        if (index >= static_cast<quint64>(freq_commands.size()))
                throw std::out_of_range("Frequency label index is out of range.");
        return freq_commands[static_cast<qsizetype>(index)];
}

std::optional<USBAccelerometer::SamplingFrequency> USBAccelerometer::samplingFrequencyFromValue(const quint64 value)
{
        for (const auto &frequency_label : USBAccelerometer::frequencyLabels())
        {
                if (static_cast<quint64>(frequency_label.first) == value)
                        return frequency_label.first;
        }
        return std::nullopt;
}

const QString USBAccelerometer::rangeCommand(const USBAccelerometer::Range range_enum)
{
        switch (range_enum)
        {
        case USBAccelerometer::Range::RANGE_2:
                return "RANGE 2";
                break;
        case USBAccelerometer::Range::RANGE_4:
                return "RANGE 4";
                break;
        case USBAccelerometer::Range::RANGE_8:
                return "RANGE 8";
                break;
        case USBAccelerometer::Range::RANGE_16:
                return "RANGE 16";
                break;
        default:
                throw std::invalid_argument("Unknown range.");
                break;
        }
}

const QVector<QPair<USBAccelerometer::Range, QString>> &USBAccelerometer::rangeLabels()
{
        static const QVector<QPair<USBAccelerometer::Range, QString>> range_pairs =
            {qMakePair(USBAccelerometer::Range::RANGE_2, "2 g"),
             qMakePair(USBAccelerometer::Range::RANGE_4, "4 g"),
             qMakePair(USBAccelerometer::Range::RANGE_8, "8 g"),
             qMakePair(USBAccelerometer::Range::RANGE_16, "16 g")};
        return range_pairs;
}

const QString USBAccelerometer::runningStateCommand(const USBAccelerometer::RunningState running_state_enum)
{
        switch (running_state_enum)
        {
        case USBAccelerometer::RunningState::STARTED:
                return "START";
                break;

        case USBAccelerometer::RunningState::STOPPED:
                return "STOP";
                break;
        default:
                throw std::invalid_argument("Unknown running state.");
                break;
        }
}

std::optional<USBAccelerometer::RunningState> USBAccelerometer::runningStateFromValue(const quint64 value)
{
        switch (value)
        {
        case static_cast<quint64>(USBAccelerometer::RunningState::STOPPED):
                return USBAccelerometer::RunningState::STOPPED;
        case static_cast<quint64>(USBAccelerometer::RunningState::STARTED):
                return USBAccelerometer::RunningState::STARTED;
        default:
                return std::nullopt;
        }
}

QPair<USBAccelerometer::Range, QString> USBAccelerometer::rangeLabel(const quint64 index)
{
        const QVector<QPair<USBAccelerometer::Range, QString>> &range_labels = USBAccelerometer::rangeLabels();
        if (index >= static_cast<quint64>(range_labels.size()))
                throw std::out_of_range("Range label index is out of range.");
        return range_labels[static_cast<qsizetype>(index)];
}

std::optional<USBAccelerometer::Range> USBAccelerometer::rangeFromValue(const quint64 value)
{
        for (const auto &range_label : USBAccelerometer::rangeLabels())
        {
                if (static_cast<quint64>(range_label.first) == value)
                        return range_label.first;
        }
        return std::nullopt;
}

const QVector<double> &USBAccelerometer::frequencyValues()
{
        static const QVector<double> freq_values = {3200.0,
                                                    1600.0,
                                                    800.0,
                                                    400.0,
                                                    200.0,
                                                    100.0,
                                                    50.0,
                                                    25.0,
                                                    12.50,
                                                    6.25,
                                                    3.125,
                                                    1.562'5,
                                                    0.781'25,
                                                    0.390'625,
                                                    0.195'312'5,
                                                    0.097'656'25};
        return freq_values;
}

double USBAccelerometer::frequencyValue(const quint64 index)
{
        const QVector<double> &freq_values = USBAccelerometer::frequencyValues();
        if (index >= static_cast<quint64>(freq_values.size()))
                throw std::out_of_range("Frequency value index is out of range.");
        return freq_values[static_cast<qsizetype>(index)];
}

double USBAccelerometer::frequencyValue(const USBAccelerometer::SamplingFrequency sampling_frequency_enum)
{
        const quint64 value = static_cast<quint64>(sampling_frequency_enum);
        if (!samplingFrequencyFromValue(value))
                throw std::invalid_argument("Unknown sampling frequency.");
        return frequencyValue(value);
}
