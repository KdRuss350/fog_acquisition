#ifndef TIMERCORE_H
#define TIMERCORE_H

#include <QObject>
#include <QTimer>
#include <QSerialPort>
#include <QSerialPortInfo>

class timerCore : public QObject
{
    Q_OBJECT
public:
    explicit timerCore(QSerialPort* serial,QByteArray arrSend, int timerInterval, QObject *parent = nullptr);
    ~timerCore();

private:
    QTimer * timer = nullptr;
    QSerialPort* serial = nullptr;
    QByteArray arrSend;
    int timerInterval;  // 定时器时间间隔


public slots:
    void SL_startTimer();
    void SL_stopTimer();

private slots:
    void SL_onTimeout();

signals:
};

#endif // TIMERCORE_H
