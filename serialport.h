#ifndef SERIALPORT_H
#define SERIALPORT_H

#include <QObject>
#include <QSerialPort>
#include <QSerialPortInfo>
#include <QFile>
#include <QThread>
#include <QTimer>

struct GyroscopeData{
    QVector<float> frame;
    QVector<float> wx;
    QVector<float> wy;
    QVector<float> wz;
    QVector<float> temp;
};

struct AvgStdPre{
    float prev_avg_ratex;
    float prev_avg_ratey;
    float prev_avg_ratez;
    float prev_std_ratex;
    float prev_std_ratey;
    float prev_std_ratez;
};

class serialPort : public QObject
{
    Q_OBJECT
public:
    explicit serialPort(int id, const QString& portName, int frequency, int bufferSize, double scaleFactor, QString path,
                        QObject *parent = nullptr);
    ~serialPort();

private:
    void initParams();
    void updateFileHeader(const QString &newHeader);
    bool openPort();
    void closePort();
    qint64 writeData(const QByteArray &data);
    void doSolveData(const QByteArray& arr);
    bool verifyChecksum(const QByteArray& frame);
    void parseData(const QByteArray& Frame);
    qint32 convertToComplement(const QByteArray& hexBytes);
    void get_Bias_Drift();
    float calculateMean(const QVector<float>& data);
    float calculateStandardDeviation(const QVector<float>& data);

private:
    QSerialPort* serial = nullptr;      // 串口对象
    QFile * file = nullptr;             // 保存数据
    QTimer * timer = nullptr;

    int id;             // 陀螺编号
    QString portName;   // 串口名
    int timerInterval;  // 定时器时间间隔
    int bufferSize;     // 滑动窗口长度
    double scaleFactor; // 标度因子
    QString path;       // 保存文件的路径
    QByteArray arrSend; // 需要发送的指令

    int line_count = 0;     // 记录帧包数量
    QByteArray buffer;      // 缓冲区，存储接收到的数据
    GyroscopeData gyroData; // 三轴角速度
    AvgStdPre avg_std_pre;  // 记录过往均值和标准差

signals:
    void SG_OpenPortSucceed(int id);
    void SG_Send_Bias_Drift(int id, float biasX,float biasY,float biasZ,float driftX,float driftY,float driftZ,float temp);

private slots:
    void SL_readyReadData();
    void SL_timeout_TriggerDataAcquisition();

public slots:
    void SL_openPort();
    void SL_closePort();
};

#endif // SERIALPORT_H
