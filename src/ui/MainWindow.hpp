#pragma once

#include <algorithm>
#include <limits>

#include <QApplication>
#include <QChart>
#include <QChartView>
#include <QCheckBox>
#include <QCollator>
#include <QComboBox>
#include <QGroupBox>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineSeries>
#include <QList>
#include <QLogValueAxis>
#include <QMainWindow>
#include <QMenu>
#include <QMenuBar>
#include <QMessageBox>
#include <QPainter>
#include <QPointF>
#include <QPushButton>
#include <QSerialPortInfo>
#include <QString>
#include <QToolBar>
#include <QValueAxis>
#include <QVBoxLayout>
#include <QVector>
#include <QWidget>

#include "device/USBAccelerometer.hpp"
#include "dsp/DSP.hpp"
#include "services/AppController.hpp"

class MainWindow : public QMainWindow
{
    Q_OBJECT
private:
    AppController &controller_;

    // Serial port
    bool isSerialPortOpen_;
    QComboBox *portCombo_;
    QPushButton *refreshButton_;
    QPushButton *openClosePortButton_;
    QVector<QString> portNames_;
    QLabel *statusLabel_;

    // FFT window
    QComboBox *windowTypeCombo_;
    QComboBox *windowSizeCombo_;
    QComboBox *windowHoppingCombo_;

    // Group box
    QGroupBox *portGroupBox_;
    QGroupBox *fftGroupBox_;
    QGroupBox *commandsGroupBox_;

    // Device
    QComboBox *deviceSamplingFrequencyCombo_;
    QComboBox *deviceRangeCombo_;
    QPushButton *deviceStartStopButton_;
    bool deviceStartStopState_;
    bool deviceControllsEnabled_;

    // Chart
    QChart *spectrumChart_;
    QChartView *spectrumChartView_;
    QLineSeries *spectrumSeriesX_;
    QLineSeries *spectrumSeriesY_;
    QLineSeries *spectrumSeriesZ_;
    QValueAxis *chartAxisX_;
    QLogValueAxis *chartAxisY_;
    QCheckBox *xAxisCheck_;
    QCheckBox *yAxisCheck_;
    QCheckBox *zAxisCheck_;
    QVector<QPointF> spectrumPointsX_;
    QVector<QPointF> spectrumPointsY_;
    QVector<QPointF> spectrumPointsZ_;
    QVector<double> chartFreqAxisValues_;

    void getSerialPorts();
    void updateFrequencyAxis();
    void updateAxis(const Spectrum<double> &spectrum, QVector<QPointF> &points, QLineSeries *line_series);

public:
    explicit MainWindow(AppController &controller, QWidget *parent = nullptr);
private slots:
    void onOpenCloseClicked();
    void onSerialPortStateChanged(bool isOpen);
    void onPortRefreshClicked();
    void updateSpectrum();
    void updateStatus(const QString &text);
    void onDeviceRunningStateChanged(const USBAccelerometer::RunningState state);
    void onXAxisChanged(int state);
    void onYAxisChanged(int state);
    void onZAxisChanged(int state);
    void windowSizeChanged(const quint64 sizes_idx);
};
