#include "timercore.h"
#include <QThread>
#include <QDebug>

timerCore::timerCore(QSerialPort* serial,QByteArray arrSend, int timerInterval, QObject *parent)
    : QObject{parent},
    serial(serial),
    arrSend(arrSend),
    timerInterval(timerInterval)
{
    timer = new QTimer(this);
    connect(timer, &QTimer::timeout, this, &timerCore::SL_onTimeout);
}

timerCore::~timerCore()
{
    if(timer){
        if(timer->isActive()){
            timer->stop();
        }
        timer->deleteLater();
        timer = nullptr;
    }
}

// 开启定时器
void timerCore::SL_startTimer()
{
    if (!timer->isActive()) {
        timer->start(timerInterval);
        qDebug() << "Timer started in thread:" << QThread::currentThread();
    }
}

// 关闭定时器
void timerCore::SL_stopTimer()
{
    if (timer && timer->isActive()) {
        timer->stop();
        qDebug() << "Timer stopped in thread:" << QThread::currentThread();
    }
}

// 定时器处理槽函数
void timerCore::SL_onTimeout()
{
    serial->write(arrSend);
}
