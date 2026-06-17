#include "SerialWorker.hpp"

#include <QDebug>
#include <QIODevice>

SerialWorker::SerialWorker(SPSCVectorCircularBuffer<double, 3> &vcb,
                           const std::size_t hopping_samples,
                           QObject *parent) : QObject(parent),
                                              vcb_(vcb),
                                              rx_bytes_(256),
                                              serial_parser_(3),
                                              data_cnt_(0),
                                              hopping_samples_(hopping_samples)
{
}

SerialWorker::~SerialWorker() { closePort(); }

void SerialWorker::openPort(QString portName)
{
    if (serial_ == nullptr)
    {
        serial_ = new QSerialPort(this);
        connect(serial_, &QSerialPort::readyRead, this, &SerialWorker::handleReadyRead);
    }

    serial_->setPortName(portName);
    serial_->setBaudRate(QSerialPort::Baud115200);
    serial_->setDataBits(QSerialPort::Data8);
    serial_->setParity(QSerialPort::NoParity);
    serial_->setStopBits(QSerialPort::OneStop);
    serial_->setFlowControl(QSerialPort::NoFlowControl);

    if (serial_->isOpen())
        serial_->close();

    if (serial_->open(QIODevice::ReadWrite))
        emit portStateChanged(true);
    else
        emit portStateChanged(false);
}

void SerialWorker::closePort()
{
    if (serial_ != nullptr && serial_->isOpen())
    {
        serial_->close();
        emit portStateChanged(false);
    }
}

void SerialWorker::sendData(const QByteArray &data)
{
    if (serial_ != nullptr && serial_->isOpen())
        serial_->write(data);
}

void SerialWorker::handleReadyRead()
{
    std::size_t dropped_samples = 0;
    std::size_t parser_errors = 0;

    if (serial_ == nullptr)
        return;

    while (serial_->bytesAvailable() > 0)
    {
        const qint64 rx_cnt = serial_->read(reinterpret_cast<char *>(rx_bytes_.data()),
                                            rx_bytes_.size());
        if (rx_cnt <= 0)
            break;

        for (qint64 i = 0; i < rx_cnt; i++)
        {
            try
            {
                if (serial_parser_.consume_byte(rx_bytes_[i]))
                {
                    const bool written = vcb_.push(static_cast<double>(serial_parser_.getValue(0)),
                                                   static_cast<double>(serial_parser_.getValue(1)),
                                                   static_cast<double>(serial_parser_.getValue(2)));
                    if (!written)
                        dropped_samples++;

                    if (hopping_samples_ > 0 && ++data_cnt_ >= hopping_samples_)
                    {
                        emit allDataReceived();
                        data_cnt_ = 0;
                    }
                }
            }
            catch (const std::exception &)
            {
                // qWarning() << e.what() << '\n';
                parser_errors++;
            }
        }
    }
    
    if (dropped_samples > 0)
        qWarning() << "Circular buffer overflow, dropped" << dropped_samples << "samples";

    if (parser_errors > 0)
        qWarning() << "Serial parser errors:" << parser_errors;
}

void SerialWorker::hoppingChanged(const quint64 hopping_samples)
{
    data_cnt_ = 0;
    hopping_samples_ = hopping_samples;
}
