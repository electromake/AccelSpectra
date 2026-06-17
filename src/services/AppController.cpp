#include "AppController.hpp"

#include <stdexcept>

#include <QTimer>

DeviceConfig::DeviceConfig(const USBAccelerometer::SamplingFrequency sampling_frequency,
                           const USBAccelerometer::Range range,
                           const USBAccelerometer::RunningState running_state)
    : samplingFrequency(sampling_frequency),
      range(range),
      runningState(running_state)
{
    validate();
}

void DeviceConfig::validate() const
{
    if (!USBAccelerometer::samplingFrequencyFromValue(static_cast<quint64>(samplingFrequency)))
        throw std::invalid_argument("Unknown sampling frequency.");

    if (!USBAccelerometer::rangeFromValue(static_cast<quint64>(range)))
        throw std::invalid_argument("Unknown range.");

    if (!USBAccelerometer::runningStateFromValue(static_cast<quint64>(runningState)))
        throw std::invalid_argument("Unknown running state.");
}

DspConfig::DspConfig(const DSP::WindowType window_type,
                     const DSP::WindowSize window_size,
                     const DSP::WindowHopping window_hopping)
    : windowType(window_type),
      windowSize(window_size),
      windowHopping(window_hopping)
{
    validate();
}

void DspConfig::validate() const
{
    if (!DSP::windowTypeFromValue(static_cast<quint64>(windowType)))
        throw std::invalid_argument("Unknown window type.");

    if (!DSP::windowSizeFromValue(static_cast<quint64>(windowSize)))
        throw std::invalid_argument("Unknown window size type.");

    if (!DSP::windowHoppingFromValue(static_cast<quint64>(windowHopping)))
        throw std::invalid_argument("Unknown window hopping type.");
}

std::size_t DspConfig::windowSamples() const
{
    return DSP::windowSizeValue(windowSize);
}

std::size_t DspConfig::hoppingSamples() const
{
    return DSP::hoppingSamples(windowSize, windowHopping);
}

AppController::AppController(QObject *parent, const bool enable_serial_worker)
    : QObject(parent),
      spectrumX_(SPECTRUM_INIT_SIZE),
      spectrumY_(SPECTRUM_INIT_SIZE),
      spectrumZ_(SPECTRUM_INIT_SIZE),
      deviceConfig_(USBACC_INIT_FREQUENCY_ENUM,
                    USBACC_INIT_RANGE_ENUM,
                    USBACC_INIT_RUNNING_STATE),
      dspConfig_(WINDOW_TYPE_ENUM,
                 WINDOW_INIT_SIZE_ENUM,
                 WINDOW_INIT_HOPPING_ENUM),
      window_(DSP::windowTypeObject(dspConfig_.windowType, dspConfig_.windowSize)),
      hoppingSamples_(dspConfig_.hoppingSamples()),
      vcb_(CIRCULAR_BUFFER_INIT_SZIE),
      signalWindowX_(WINDOW_INIT_SIZE),
      rawWindowX_(WINDOW_INIT_SIZE),
      signalWindowY_(WINDOW_INIT_SIZE),
      rawWindowY_(WINDOW_INIT_SIZE),
      signalWindowZ_(WINDOW_INIT_SIZE),
      rawWindowZ_(WINDOW_INIT_SIZE),
      serialWorker_(enable_serial_worker ? new SerialWorker(vcb_, hoppingSamples_) : nullptr)
{
    fftPipelineX_.create_plan(signalWindowX_, spectrumX_);
    fftPipelineY_.create_plan(signalWindowY_, spectrumY_);
    fftPipelineZ_.create_plan(signalWindowZ_, spectrumZ_);

    if (serialWorker_ == nullptr)
        return;

    serialWorker_->moveToThread(&serialThread_);

    // SerialWorker -> AppController
    connect(serialWorker_, &SerialWorker::portStateChanged, this, &AppController::serialPortStateChanged);
    connect(serialWorker_, &SerialWorker::portStateChanged, this, &AppController::onSerialPortStateChanged);
    connect(serialWorker_, &SerialWorker::allDataReceived, this, &AppController::calcSpectrum);

    // AppController -> SerialWorker
    connect(this, &AppController::startSerial, serialWorker_, &SerialWorker::openPort);
    connect(this, &AppController::stopSerial, serialWorker_, &SerialWorker::closePort);
    connect(this, &AppController::sendToSerial, serialWorker_, &SerialWorker::sendData);
    connect(this, &AppController::hoppingChanged, serialWorker_, &SerialWorker::hoppingChanged);
    connect(&serialThread_, &QThread::finished, serialWorker_, &QObject::deleteLater);
    serialThread_.start();
}

const Spectrum<double> &AppController::spectrumX() const noexcept { return spectrumX_; }

const Spectrum<double> &AppController::spectrumY() const noexcept { return spectrumY_; }

const Spectrum<double> &AppController::spectrumZ() const noexcept { return spectrumZ_; }

USBAccelerometer::SamplingFrequency AppController::deviceSamplingFrequency() const noexcept { return deviceConfig_.samplingFrequency; }

USBAccelerometer::Range AppController::deviceRange() const noexcept { return deviceConfig_.range; }

USBAccelerometer::RunningState AppController::deviceRunningState() const noexcept { return deviceConfig_.runningState; }

DSP::WindowType AppController::windowType() const noexcept { return dspConfig_.windowType; }

DSP::WindowSize AppController::windowSize() const noexcept { return dspConfig_.windowSize; }

DSP::WindowHopping AppController::windowHopping() const noexcept { return dspConfig_.windowHopping; }

std::size_t AppController::hoppingSamples() const noexcept { return hoppingSamples_; }

const WindowBase &AppController::window() const noexcept { return *window_; }

void AppController::calcSpectrum()
{
    const std::size_t window_size = dspConfig_.windowSamples();
    const std::size_t hopping_samples = hoppingSamples_;

    if (hopping_samples == 0 || hopping_samples > window_size)
        return;

    if (vcb_.size() < hopping_samples)
        return;

    std::memmove(rawWindowX_.data(),
                 rawWindowX_.data() + hopping_samples,
                 (window_size - hopping_samples) * sizeof(double));

    std::memmove(rawWindowY_.data(),
                 rawWindowY_.data() + hopping_samples,
                 (window_size - hopping_samples) * sizeof(double));

    std::memmove(rawWindowZ_.data(),
                 rawWindowZ_.data() + hopping_samples,
                 (window_size - hopping_samples) * sizeof(double));

    const auto popped = vcb_.pop_many(hopping_samples,
                                      rawWindowX_.data() + (window_size - hopping_samples),
                                      rawWindowY_.data() + (window_size - hopping_samples),
                                      rawWindowZ_.data() + (window_size - hopping_samples));

    if (popped != hopping_samples)
        return;

    std::copy(rawWindowX_.data(), rawWindowX_.data() + window_size, signalWindowX_.data());
    std::copy(rawWindowY_.data(), rawWindowY_.data() + window_size, signalWindowY_.data());
    std::copy(rawWindowZ_.data(), rawWindowZ_.data() + window_size, signalWindowZ_.data());

    signalWindowX_.scale(G_SCALE);
    signalWindowY_.scale(G_SCALE);
    signalWindowZ_.scale(G_SCALE);

    signalWindowX_.removeDC();
    signalWindowY_.removeDC();
    signalWindowZ_.removeDC();

    window_->apply(signalWindowX_);
    window_->apply(signalWindowY_);
    window_->apply(signalWindowZ_);

    fftPipelineX_.calc(signalWindowX_, spectrumX_);
    fftPipelineY_.calc(signalWindowY_, spectrumY_);
    fftPipelineZ_.calc(signalWindowZ_, spectrumZ_);

    emit spectrumReady();
}

void AppController::windowTypeChanged(const DSP::WindowType window_type_enum)
{
    const DspConfig next_config(window_type_enum, dspConfig_.windowSize, dspConfig_.windowHopping);

    window_ = DSP::windowTypeObject(next_config.windowType, next_config.windowSize);
    dspConfig_ = next_config;
}

void AppController::updateHopping()
{
    const auto window_size = dspConfig_.windowSamples();
    const auto hopping_samples = dspConfig_.hoppingSamples();
    if (hopping_samples == 0 || hopping_samples > window_size)
        return;
    hoppingSamples_ = hopping_samples;
    emit hoppingChanged(hoppingSamples_);
}

void AppController::windowHoppingChanged(const DSP::WindowHopping window_hopping_enum)
{
    const DspConfig next_config(dspConfig_.windowType, dspConfig_.windowSize, window_hopping_enum);

    dspConfig_ = next_config;
    updateHopping();
}

void AppController::windowSizeChanged(const DSP::WindowSize window_size_enum)
{
    const DspConfig next_config(dspConfig_.windowType, window_size_enum, dspConfig_.windowHopping);

    const std::size_t window_size = next_config.windowSamples();
    // Resize
    rawWindowX_.resize(window_size);
    rawWindowY_.resize(window_size);
    rawWindowZ_.resize(window_size);
    signalWindowX_.resize(window_size);
    signalWindowY_.resize(window_size);
    signalWindowZ_.resize(window_size);
    spectrumX_.resize(window_size / 2 + 1);
    spectrumY_.resize(window_size / 2 + 1);
    spectrumZ_.resize(window_size / 2 + 1);
    window_->resize(window_size);

    // Clear
    std::fill(rawWindowX_.data(), rawWindowX_.data() + window_size, 0.0);
    std::fill(rawWindowY_.data(), rawWindowY_.data() + window_size, 0.0);
    std::fill(rawWindowZ_.data(), rawWindowZ_.data() + window_size, 0.0);

    // Recreate new FFT plan
    fftPipelineX_.create_plan(signalWindowX_, spectrumX_);
    fftPipelineY_.create_plan(signalWindowY_, spectrumY_);
    fftPipelineZ_.create_plan(signalWindowZ_, spectrumZ_);

    dspConfig_ = next_config;
    updateHopping();
}

void AppController::deviceFrequencyChanged(const USBAccelerometer::SamplingFrequency frequency_enum)
{
    const DeviceConfig next_config(frequency_enum, deviceConfig_.range, deviceConfig_.runningState);

    deviceConfig_ = next_config;
    emit sendToSerial(USBAccelerometer::frequencyCommand(frequency_enum).toUtf8());
}

void AppController::deviceRangeChanged(const USBAccelerometer::Range range_enum)
{
    const DeviceConfig next_config(deviceConfig_.samplingFrequency, range_enum, deviceConfig_.runningState);

    deviceConfig_ = next_config;
    emit sendToSerial(USBAccelerometer::rangeCommand(range_enum).toUtf8());
}

void AppController::setDeviceRunningState(USBAccelerometer::RunningState state)
{
    if (deviceConfig_.runningState == state)
        return;

    const DeviceConfig next_config(deviceConfig_.samplingFrequency, deviceConfig_.range, state);

    deviceConfig_ = next_config;
    emit sendToSerial(USBAccelerometer::runningStateCommand(state).toUtf8());
    emit deviceRunningStateChanged(state);
}

void AppController::toggleDeviceRunningState()
{
    const auto next = deviceConfig_.runningState == USBAccelerometer::RunningState::STARTED
                          ? USBAccelerometer::RunningState::STOPPED
                          : USBAccelerometer::RunningState::STARTED;

    setDeviceRunningState(next);
}
void AppController::onSerialPortStateChanged(bool is_open)
{
    if (!is_open)
        return;
    QTimer::singleShot(1000, this,
                       [this]()
                       {
                           emit sendToSerial(USBAccelerometer::frequencyCommand(deviceConfig_.samplingFrequency).toUtf8());
                       });
    QTimer::singleShot(1100, this,
                       [this]()
                       {
                           emit sendToSerial(USBAccelerometer::rangeCommand(deviceConfig_.range).toUtf8());
                       });
    QTimer::singleShot(1200, this,
                       [this]()
                       {
                           emit sendToSerial(USBAccelerometer::runningStateCommand(deviceConfig_.runningState).toUtf8());
                       });
}

AppController::~AppController()
{
    if (serialWorker_ == nullptr)
        return;

    emit stopSerial();
    serialThread_.quit();
    serialThread_.wait();
}
