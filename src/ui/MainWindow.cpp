#include "MainWindow.hpp"

#include <cmath>

#include <QVariant>

namespace
{
    bool comboItemValue(const QComboBox *combo, const int index, quint64 &value)
    {
        if (combo == nullptr || index < 0)
            return false;

        const QVariant item_data = combo->itemData(index);
        if (!item_data.isValid())
            return false;

        bool ok = false;
        value = item_data.toULongLong(&ok);
        return ok;
    }
}

MainWindow::MainWindow(AppController &controller, QWidget *parent)
    : QMainWindow(parent),
      controller_(controller),
      isSerialPortOpen_(false),
      deviceStartStopState_(true),
      deviceControllsEnabled_(false)
{
    auto *central = new QWidget(this);
    setCentralWidget(central);

    // ----------------------------------------
    // SERIAL PORT
    // ----------------------------------------
    openClosePortButton_ = new QPushButton("Open", central);
    refreshButton_ = new QPushButton("Refresh", central);
    statusLabel_ = new QLabel("Status: disconnected", central);
    portCombo_ = new QComboBox(central);
    onPortRefreshClicked();

    // ----------------------------------------
    // DEVICE
    // ----------------------------------------
    deviceStartStopButton_ = new QPushButton("Stop", central);
    deviceStartStopButton_->setText(USBACC_INIT_RUNNING_STATE == USBAccelerometer::RunningState::STARTED ? "Stop" : "Start");
    deviceSamplingFrequencyCombo_ = new QComboBox(central);
    deviceRangeCombo_ = new QComboBox(central);
    for (auto &&frequency_label : USBAccelerometer::frequencyLabels())
        deviceSamplingFrequencyCombo_->addItem(frequency_label.second, static_cast<quint64>(frequency_label.first));

    const int frequency_label_idx = deviceSamplingFrequencyCombo_->findData(static_cast<quint64>(controller_.deviceSamplingFrequency()));
    if (frequency_label_idx >= 0)
        deviceSamplingFrequencyCombo_->setCurrentIndex(frequency_label_idx);

    for (auto &&range_label : USBAccelerometer::rangeLabels())
        deviceRangeCombo_->addItem(range_label.second, static_cast<quint64>(range_label.first));

    const int range_label_idx = deviceRangeCombo_->findData(static_cast<quint64>(controller_.deviceRange()));
    if (range_label_idx >= 0)
        deviceRangeCombo_->setCurrentIndex(range_label_idx);

    // ----------------------------------------
    // FFT WINDOW
    // ----------------------------------------
    windowTypeCombo_ = new QComboBox(central);
    for (auto &&type_label : DSP::windowTypes())
        windowTypeCombo_->addItem(type_label.second, static_cast<quint64>(type_label.first));

    const int type_combo_idx = windowTypeCombo_->findData(static_cast<quint64>(controller_.windowType()));
    if (type_combo_idx >= 0)
        windowTypeCombo_->setCurrentIndex(type_combo_idx);

    windowSizeCombo_ = new QComboBox(central);
    for (auto &&type_label : DSP::windowSizes())
        windowSizeCombo_->addItem(type_label.second, static_cast<quint64>(type_label.first));

    const int size_combo_idx = windowSizeCombo_->findData(static_cast<quint64>(controller_.windowSize()));
    if (size_combo_idx >= 0)
        windowSizeCombo_->setCurrentIndex(size_combo_idx);

    windowHoppingCombo_ = new QComboBox(central);
    for (auto &&type_label : DSP::hoppingSizes())
        windowHoppingCombo_->addItem(type_label.second, static_cast<quint64>(type_label.first));

    const int hopping_combo_idx = windowHoppingCombo_->findData(static_cast<quint64>(controller_.windowHopping()));
    if (hopping_combo_idx >= 0)
        windowHoppingCombo_->setCurrentIndex(hopping_combo_idx);

    // ----------------------------------------
    // MENU BAR
    // ----------------------------------------
    QMenuBar *bar = menuBar();

    QMenu *fileMenu = bar->addMenu("File");
    QMenu *helpMenu = bar->addMenu("Help");

    // Add menu actions
    // QAction *openAction = fileMenu->addAction("Open");
    QAction *exitAction = fileMenu->addAction("Exit");

    // Help menu actions
    QAction *aboutAction = helpMenu->addAction("About");
    QAction *aboutQtAction = helpMenu->addAction("About Qt");

    // ----------------------------------------
    // CHART
    // ----------------------------------------
    spectrumChart_ = new QChart();
    spectrumChart_->legend()->hide();

    spectrumSeriesX_ = new QLineSeries(this);
    spectrumSeriesY_ = new QLineSeries(this);
    spectrumSeriesZ_ = new QLineSeries(this);

    spectrumChart_->addSeries(spectrumSeriesX_);
    spectrumChart_->addSeries(spectrumSeriesY_);
    spectrumChart_->addSeries(spectrumSeriesZ_);

    chartAxisX_ = new QValueAxis(this);
    chartAxisX_->setTitleText("Frequency [Hz]");
    updateFrequencyAxis();

    chartAxisY_ = new QLogValueAxis(this);
    chartAxisY_->setTitleText("Magnitude");
    chartAxisY_->setBase(10.0);
    chartAxisY_->setRange(1.0e-2, 1.0e5);
    chartAxisY_->setLabelFormat("%.0e");

    spectrumChart_->addAxis(chartAxisX_, Qt::AlignBottom);
    spectrumChart_->addAxis(chartAxisY_, Qt::AlignLeft);
    spectrumSeriesX_->attachAxis(chartAxisX_);
    spectrumSeriesX_->attachAxis(chartAxisY_);

    spectrumSeriesY_->attachAxis(chartAxisX_);
    spectrumSeriesY_->attachAxis(chartAxisY_);

    spectrumSeriesZ_->attachAxis(chartAxisX_);
    spectrumSeriesZ_->attachAxis(chartAxisY_);

    spectrumChartView_ = new QChartView(spectrumChart_, central);
    spectrumChartView_->setRenderHint(QPainter::Antialiasing);

    xAxisCheck_ = new QCheckBox("Channel X");
    yAxisCheck_ = new QCheckBox("Channel Y");
    zAxisCheck_ = new QCheckBox("Channel Z");
    xAxisCheck_->setChecked(true);
    yAxisCheck_->setChecked(true);
    zAxisCheck_->setChecked(true);

    // ----------------------------------------
    // LAYOUTS
    // ----------------------------------------
    // FFT
    auto *fftLayout = new QHBoxLayout();
    fftLayout->addWidget(windowTypeCombo_);
    fftLayout->addWidget(windowSizeCombo_);
    fftLayout->addWidget(windowHoppingCombo_);
    fftLayout->addStretch();
    fftGroupBox_ = new QGroupBox("FFT");
    fftGroupBox_->setLayout(fftLayout);

    // Serial port
    auto *controlsLayout = new QHBoxLayout();
    controlsLayout->addWidget(portCombo_);
    controlsLayout->addWidget(refreshButton_);
    controlsLayout->addWidget(openClosePortButton_);
    controlsLayout->addStretch();
    portGroupBox_ = new QGroupBox("Port");
    portGroupBox_->setLayout(controlsLayout);

    // Device
    auto *commandsLayout = new QHBoxLayout();
    commandsLayout->addWidget(deviceStartStopButton_);
    commandsLayout->addWidget(deviceSamplingFrequencyCombo_);
    commandsLayout->addWidget(deviceRangeCombo_);

    commandsLayout->addWidget(xAxisCheck_);
    commandsLayout->addWidget(yAxisCheck_);
    commandsLayout->addWidget(zAxisCheck_);

    commandsLayout->addStretch();
    commandsGroupBox_ = new QGroupBox("USB Accelerometer");
    commandsGroupBox_->setLayout(commandsLayout);

    // Layouts
    auto *topLayoutHorizontal = new QHBoxLayout();
    topLayoutHorizontal->addWidget(portGroupBox_);
    topLayoutHorizontal->addWidget(commandsGroupBox_);
    topLayoutHorizontal->addWidget(fftGroupBox_);
    topLayoutHorizontal->addStretch();

    auto *mainLayout = new QVBoxLayout(central);
    mainLayout->addLayout(topLayoutHorizontal);
    mainLayout->addWidget(spectrumChartView_, 1);
    mainLayout->addWidget(statusLabel_);

    // ----------------------------------------
    // CONNECT ACTIONS
    // ----------------------------------------
    // Port
    connect(openClosePortButton_, &QPushButton::clicked, this, &MainWindow::onOpenCloseClicked);
    connect(&controller_, &AppController::serialPortStateChanged, this, &MainWindow::onSerialPortStateChanged);
    connect(refreshButton_, &QPushButton::clicked, this, &MainWindow::onPortRefreshClicked);

    connect(xAxisCheck_, &QCheckBox::stateChanged, this, &MainWindow::onXAxisChanged);
    connect(yAxisCheck_, &QCheckBox::stateChanged, this, &MainWindow::onYAxisChanged);
    connect(zAxisCheck_, &QCheckBox::stateChanged, this, &MainWindow::onZAxisChanged);

    connect(&controller_, &AppController::spectrumReady, this, &MainWindow::updateSpectrum);

    // Device
    connect(deviceStartStopButton_, &QPushButton::clicked, &controller_, &AppController::toggleDeviceRunningState);
    connect(&controller_, &AppController::deviceRunningStateChanged, this, &MainWindow::onDeviceRunningStateChanged);

    connect(deviceSamplingFrequencyCombo_,
            static_cast<void (QComboBox::*)(int)>(&QComboBox::currentIndexChanged),
            &controller_,
            [this](const int index)
            {
                quint64 value = 0;
                if (!comboItemValue(deviceSamplingFrequencyCombo_, index, value))
                    return;

                const auto sampling_freq = USBAccelerometer::samplingFrequencyFromValue(value);
                if (!sampling_freq)
                    return;

                controller_.deviceFrequencyChanged(*sampling_freq);
                updateFrequencyAxis();
            });

    connect(deviceRangeCombo_,
            static_cast<void (QComboBox::*)(int)>(&QComboBox::currentIndexChanged),
            &controller_,
            [this](const int index)
            {
                quint64 value = 0;
                if (!comboItemValue(deviceRangeCombo_, index, value))
                    return;

                const auto range = USBAccelerometer::rangeFromValue(value);
                if (!range)
                    return;

                controller_.deviceRangeChanged(*range);
            });

    // FFT
    connect(windowTypeCombo_,
            static_cast<void (QComboBox::*)(int)>(&QComboBox::currentIndexChanged),
            &controller_,
            [this](const int index)
            {
                quint64 value = 0;
                if (!comboItemValue(windowTypeCombo_, index, value))
                    return;

                const auto window_type = DSP::windowTypeFromValue(value);
                if (!window_type)
                    return;

                controller_.windowTypeChanged(*window_type);
            });
    connect(windowSizeCombo_,
            static_cast<void (QComboBox::*)(int)>(&QComboBox::currentIndexChanged),
            &controller_,
            [this](const int index)
            {
                quint64 value = 0;
                if (!comboItemValue(windowSizeCombo_, index, value))
                    return;

                const auto window_size = DSP::windowSizeFromValue(value);
                if (!window_size)
                    return;

                controller_.windowSizeChanged(*window_size);
            });
    connect(windowHoppingCombo_,
            static_cast<void (QComboBox::*)(int)>(&QComboBox::currentIndexChanged),
            &controller_,
            [this](const int index)
            {
                quint64 value = 0;
                if (!comboItemValue(windowHoppingCombo_, index, value))
                    return;

                const auto window_hopping = DSP::windowHoppingFromValue(value);
                if (!window_hopping)
                    return;

                controller_.windowHoppingChanged(*window_hopping);
            });
    connect(windowSizeCombo_, &QComboBox::currentIndexChanged, this, &MainWindow::windowSizeChanged);

    // Menu
    connect(aboutAction, &QAction::triggered, this,
            [this]()
            {
                QMessageBox::about(
                    this,
                    "About Accelerometer Spectrum Analyser",
                    "<b>Accelerometer Spectrum Analyser</b><br><br>"
                    "A Qt application for viewing accelerometer spectrum data.<br><br>"
                    "Version: 0.1.0<br><br>"
                    "<a href=\"https://electromake.pl/\">https://electromake.pl/</a>");
            });
    connect(aboutQtAction, &QAction::triggered, qApp, &QApplication::aboutQt);
    connect(exitAction, &QAction::triggered, this, &QWidget::close);

    resize(1200, 800);
    setWindowTitle("Accelerometer Spectrum Analyser");
}

void MainWindow::onOpenCloseClicked()
{
    if (isSerialPortOpen_)
        emit controller_.stopSerial();
    else
        emit controller_.startSerial(portCombo_->currentText());
}

void MainWindow::onSerialPortStateChanged(bool isOpen)
{
    isSerialPortOpen_ = isOpen;
    openClosePortButton_->setText(isOpen ? "Close" : "Open");
    statusLabel_->setText(isOpen ? "Status: connected" : "Status: disconnected");
}

void MainWindow::windowSizeChanged(const quint64 sizes_idx)
{
    Q_UNUSED(sizes_idx);
    updateFrequencyAxis();
}

void MainWindow::onDeviceRunningStateChanged(USBAccelerometer::RunningState state)
{
    deviceStartStopButton_->setText(state == USBAccelerometer::RunningState::STARTED ? "Stop" : "Start");
}

void MainWindow::onXAxisChanged(int state) { spectrumSeriesX_->setVisible(state == Qt::Checked); }
void MainWindow::onYAxisChanged(int state) { spectrumSeriesY_->setVisible(state == Qt::Checked); }
void MainWindow::onZAxisChanged(int state) { spectrumSeriesZ_->setVisible(state == Qt::Checked); }

void MainWindow::updateFrequencyAxis()
{
    const double window_size = static_cast<double>(DSP::windowSizeValue(controller_.windowSize()));
    const double sampling_frequency = USBAccelerometer::frequencyValue(controller_.deviceSamplingFrequency());
    const quint64 spectrum_size = window_size / 2 + 1;
    chartFreqAxisValues_.resize(spectrum_size);

    for (quint64 i = 0; i < spectrum_size; i++)
        chartFreqAxisValues_[i] = static_cast<double>(i) * sampling_frequency / window_size;

    spectrumPointsX_.resize(spectrum_size);
    spectrumPointsY_.resize(spectrum_size);
    spectrumPointsZ_.resize(spectrum_size);
    for (std::size_t i = 0; i < spectrum_size; i++)
    {
        spectrumPointsX_[i].setX(chartFreqAxisValues_[i]);
        spectrumPointsY_[i].setX(chartFreqAxisValues_[i]);
        spectrumPointsZ_[i].setX(chartFreqAxisValues_[i]);
    }

    chartAxisX_->setRange(0.0, sampling_frequency / 2.0);
}

void MainWindow::updateAxis(const Spectrum<double> &spectrum, QVector<QPointF> &points, QLineSeries *line_series)
{
    Q_ASSERT(points.size() == static_cast<qsizetype>(spectrum.size()));

    const std::complex<double> *spec = spectrum.data();
    for (std::size_t i = 0; i < spectrum.size(); i++)
    {
        double y = std::abs(spec[i]);
        if (!std::isfinite(y) || y <= 0.0)
            y = 1e-12;

        points[static_cast<qsizetype>(i)].setY(y);
    }

    line_series->replace(points);
}

void MainWindow::updateSpectrum()
{
    if (xAxisCheck_->isChecked())
        updateAxis(controller_.spectrumX(), spectrumPointsX_, spectrumSeriesX_);

    if (yAxisCheck_->isChecked())
        updateAxis(controller_.spectrumY(), spectrumPointsY_, spectrumSeriesY_);

    if (zAxisCheck_->isChecked())
        updateAxis(controller_.spectrumZ(), spectrumPointsZ_, spectrumSeriesZ_);
}

void MainWindow::updateStatus(const QString &text) { statusLabel_->setText(text); }

void MainWindow::getSerialPorts()
{
    portNames_.clear();
    const auto serialPortInfos = QSerialPortInfo::availablePorts();
    for (const QSerialPortInfo &portInfo : serialPortInfos)
        portNames_.push_back(portInfo.portName());

    QCollator collator;
    collator.setNumericMode(true);
    std::sort(portNames_.begin(), portNames_.end(),
              [&collator](const QString &lhs, const QString &rhs)
              { return collator.compare(lhs, rhs) < 0; });
}

void MainWindow::onPortRefreshClicked()
{
    getSerialPorts();
    portCombo_->clear();
    for (auto &portName : portNames_)
        portCombo_->addItem(portName);
}
