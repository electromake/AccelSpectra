#pragma once

#include <cstddef>
#include <vector>

#include <QByteArray>
#include <QObject>
#include <QSerialPort>
#include <QString>

#include "data/SerialParser.hpp"
#include "data/SPSCVectorCircularBuffer.hpp"


class SerialWorker : public QObject
{
    Q_OBJECT
private:
    SPSCVectorCircularBuffer<double, 3> &vcb_;
    QSerialPort *serial_ = nullptr;
    std::vector<unsigned char> rx_bytes_;
    SerialParser<int> serial_parser_;
    std::size_t data_cnt_;
    std::size_t hopping_samples_;

signals:
    void portStateChanged(bool isOpen);
    void allDataReceived();

public slots:
    void openPort(QString portName);
    void closePort();
    void sendData(const QByteArray &data);
    void handleReadyRead();
    void hoppingChanged(const quint64 hopping_samples);

public:
    explicit SerialWorker(SPSCVectorCircularBuffer<double, 3> &vcb, const std::size_t hopping, QObject *parent = nullptr);
    ~SerialWorker();
};
