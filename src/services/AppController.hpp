#pragma once
#include <cstddef>
#include <memory>

#include "data/SignalWindow.hpp"
#include "data/Spectrum.hpp"
#include "data/SPSCVectorCircularBuffer.hpp"
#include "device/SerialWorker.hpp"
#include "device/USBAccelerometer.hpp"
#include "dsp/DSP.hpp"
#include "dsp/FFTPipeline.hpp"
#include "dsp/WindowBase.hpp"

#include <QObject>
#include <QThread>

#define CIRCULAR_BUFFER_INIT_SZIE 131'072 // 1 MB

#define USBACC_INIT_FREQUENCY_ENUM USBAccelerometer::SamplingFrequency::FREQ_3200
#define USBACC_INIT_RANGE_ENUM USBAccelerometer::Range::RANGE_2
#define USBACC_INIT_RUNNING_STATE USBAccelerometer::RunningState::STARTED

#define WINDOW_INIT_SIZE_ENUM DSP::WindowSize::SIZE_1024
#define WINDOW_INIT_SIZE DSP::windowSizeValue(WINDOW_INIT_SIZE_ENUM)

#define WINDOW_INIT_HOPPING_ENUM DSP::WindowHopping::HOP_25_PERCENT
#define WINDOW_TYPE_ENUM DSP::WindowType::Hamming

#define SPECTRUM_INIT_SIZE (WINDOW_INIT_SIZE / 2 + 1)

#define G_SCALE (9.81 / 255.0)

struct DeviceConfig
{
    DeviceConfig(USBAccelerometer::SamplingFrequency sampling_frequency,
                 USBAccelerometer::Range range,
                 USBAccelerometer::RunningState running_state);

    void validate() const;

    USBAccelerometer::SamplingFrequency samplingFrequency;
    USBAccelerometer::Range range;
    USBAccelerometer::RunningState runningState;
};

struct DspConfig
{
    DspConfig(DSP::WindowType window_type,
              DSP::WindowSize window_size,
              DSP::WindowHopping window_hopping);

    void validate() const;
    std::size_t windowSamples() const;
    std::size_t hoppingSamples() const;

    DSP::WindowType windowType;
    DSP::WindowSize windowSize;
    DSP::WindowHopping windowHopping;
};

class AppController : public QObject
{
    Q_OBJECT
public:
    explicit AppController(QObject *parent = nullptr, bool enable_serial_worker = true);
    ~AppController();

    void updateHopping();

    const Spectrum<double> &spectrumX() const noexcept;
    const Spectrum<double> &spectrumY() const noexcept;
    const Spectrum<double> &spectrumZ() const noexcept;
    USBAccelerometer::SamplingFrequency deviceSamplingFrequency() const noexcept;
    USBAccelerometer::Range deviceRange() const noexcept;
    USBAccelerometer::RunningState deviceRunningState() const noexcept;
    DSP::WindowType windowType() const noexcept;
    DSP::WindowSize windowSize() const noexcept;
    DSP::WindowHopping windowHopping() const noexcept;
    std::size_t hoppingSamples() const noexcept;
    const WindowBase &window() const noexcept;

private:
    Spectrum<double> spectrumX_;
    Spectrum<double> spectrumY_;
    Spectrum<double> spectrumZ_;

    DeviceConfig deviceConfig_;
    DspConfig dspConfig_;
    std::unique_ptr<WindowBase> window_;
    std::size_t hoppingSamples_;

    SPSCVectorCircularBuffer<double, 3> vcb_;
    SignalWindow<double> signalWindowX_, rawWindowX_;
    SignalWindow<double> signalWindowY_, rawWindowY_;
    SignalWindow<double> signalWindowZ_, rawWindowZ_;
    FFTPipeline fftPipelineX_;
    FFTPipeline fftPipelineY_;
    FFTPipeline fftPipelineZ_;
    SerialWorker *serialWorker_;
    QThread serialThread_;

private slots:
    void calcSpectrum();

public slots:
    void deviceFrequencyChanged(const USBAccelerometer::SamplingFrequency frequency_enum);
    void deviceRangeChanged(const USBAccelerometer::Range range_enum);

public slots:
    void setDeviceRunningState(USBAccelerometer::RunningState state);
    void toggleDeviceRunningState();

    void windowTypeChanged(const DSP::WindowType window_type_enum);
    void windowSizeChanged(const DSP::WindowSize window_size_enum);
    void windowHoppingChanged(const DSP::WindowHopping window_hopping_enum);
    void onSerialPortStateChanged(bool is_open);

signals:
    void startSerial(QString port_name);
    void stopSerial();
    void sendToSerial(QByteArray data);
    void serialPortStateChanged(bool is_open);
    void spectrumReady();
    void hoppingChanged(const quint64 length);
    void deviceRunningStateChanged(const USBAccelerometer::RunningState state);
};
