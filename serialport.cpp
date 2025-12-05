#include "serialport.h"
#include <QDebug>
#include <numeric>   // std::accumulate
#include <cmath>     // std::sqrt
#include <QtEndian>
#include <QDateTime>

serialPort::serialPort(int id, const QString& portName, int frequency, int bufferSize, double scaleFactor, QString path, QObject *parent)
    : QObject{parent},
      id(id),
      portName(portName),
      bufferSize(bufferSize),
      scaleFactor(scaleFactor),
      path(path)
{
    timerInterval = int((1.0 / double(frequency)) * 1000.0);
}

serialPort::~serialPort()
{
    closePort();
}

void serialPort::initParams(){
    line_count = 0;

    // 清空过往数据
    arrSend.clear();
    arrSend.resize(0);

    // 创建要发送的数据包
    arrSend.append(char(0xEB));  // 标识符
    arrSend.append(char(0x00));  // 数据长度
    arrSend.append(char(0x00));  // 地址码
    arrSend.append(char(0x00));  // 命令字

    // 新建保存文件类对象
    if(this->path != ""){
        QDateTime time = QDateTime::currentDateTime();
        QString dateTime = time.toString("yyyyMMdd_hhmmss");
        QString csvFile = this->path + QString("/陀螺%1_%2.txt").arg(id).arg(dateTime);
        file = new QFile(csvFile);
        if(!file->open(QIODevice::ReadWrite | QIODevice::Text)){ // 打开文件
            delete file;
            file = nullptr;
        }else{ // 写入标题
            QTextStream out(file);
            out << "0000000000000000000000\n1\n7\n"
                << scaleFactor << "\n"
                << scaleFactor << "\n"
                << scaleFactor << "\n"
                << "1\n16\n16\n16\n\n\n";
        }
    }
}

void serialPort::updateFileHeader(const QString &newHeader)
{
    if(file){
        if(file->isOpen()){
            // 移动到文件开头
            file->seek(0);

            // 读取第一行
            QTextStream in(file);
            QString firstLine = in.readLine();
            qint64 firstLineLength = firstLine.toUtf8().size() + 1;  // 包括换行符

            if (newHeader.size() > firstLineLength) {
                qDebug() << "New header is longer than the original header. Cannot overwrite safely.";
                return;
            }
            // qDebug() << "firstLine:" << firstLine<<"firstLine长度:"<<firstLine.length();

            // 移动到文件开头
            file->seek(0);

            // 覆盖第一行
            QTextStream out(file);
            QString paddedHeader = newHeader.leftJustified(firstLine.length(), ' ');
            // qDebug() <<"paddedHeader:"<<paddedHeader<<"paddedHeader长度:"<<paddedHeader.length();
            out << paddedHeader << "\n";
        }
    }
}

// 打开串口
bool serialPort::openPort()
{
    // 如果串口已经存在，先关闭已打开的串口，避免资源冲突
    if(serial){
        closePort();
    }

    // 创建 QSerialPort 对象，使用传入的端口名称
    serial = new QSerialPort(portName);

    // 尝试以读写模式打开串口
    if (serial->open(QIODevice::ReadWrite))
    {
        serial->flush();  // 清空串口缓冲区，确保数据不会残留

        // 配置串口参数
        serial->setBaudRate((QSerialPort::BaudRate)115200); // 设置波特率
        serial->setParity((QSerialPort::Parity)3);          // 设置校验位, 3表示奇校验
        serial->setDataBits((QSerialPort::DataBits)8);      // 设置数据位为8位
        serial->setStopBits((QSerialPort::StopBits)1);      // 设置停止位为1位
        serial->setFlowControl(QSerialPort::NoFlowControl); // 不使用流控制

        // 当串口有数据可读时，触发 readyRead 信号，调用 SL_readyReadData 槽函数处理数据
        connect(serial, &QSerialPort::readyRead, this, &serialPort::SL_readyReadData);

        // 初始化文件保存对象
        initParams();

        timer = new QTimer;
        timer->setInterval(timerInterval);
        connect(timer, &QTimer::timeout, this, &serialPort::SL_timeout_TriggerDataAcquisition);
        timer->start();

        // 发送串口打开成功信号
        emit SG_OpenPortSucceed(id);
        return true;  // 返回 true，表示串口成功打开
    }
    else {
        // 如果串口打开失败，释放资源，防止内存泄漏
        closePort();
        return false;  // 返回 false，表示串口打开失败
    }
}

// 关闭串口
void serialPort::closePort()
{
    if(timer){
        if(timer->isActive()){
            timer->stop();
        }
        delete timer;
        timer = nullptr;
    }

    if(serial){
        if(serial->isOpen()){
            updateFileHeader(QString::number(line_count));
            serial->close();    // 关闭串口
        }
        delete serial;      // 释放串口对象内存
        serial = nullptr;   // 置空指针，防止悬空指针访问
    }

    if(file){
        if(file->isOpen()){
            file->close();  // 关闭文件
        }
        delete file;        // 释放文件类对象
        file = nullptr;     // 置空指针，防止悬空指针访问
    }

}

// 处理接收到的字节数据
void serialPort::doSolveData(const QByteArray& arr) {

    buffer.append(arr);  // 将接收到的数据追加到缓冲区
    // qDebug() << "buffer:" << buffer.toHex();

    while (buffer.size() >= 22) {  // 最小帧长度为22字节
        int startIndex = buffer.indexOf(0x14);  // 查找标识符0x14出现的第一个位置

        if (startIndex == -1) {
            buffer.clear();  // 没有找到标识符，清空缓冲区
            return;
        }

        if (buffer.size() - startIndex < 22) {
            // 数据长度不足一帧，等待下一次数据
            return;
        }

        QByteArray frame = buffer.mid(startIndex, 22);

        // 校验和验证
        if (verifyChecksum(frame)) { // 校验成功
            parseData(frame);
            // 移除已处理的数据帧
            buffer.remove(0, startIndex + 22);
        }else { // 校验失败，跳过当前标识符
            buffer.remove(0, startIndex + 1);
            continue;
        }
    }
}

// 校验和计算
bool serialPort::verifyChecksum(const QByteArray& frame) {
    if(frame[1] != 0x0F) return false; // 陀螺数据无效, 直接返回

    quint8 checksum = 0;
    for (int i = 1; i < frame.size() - 1; ++i) {  // 从第2字节开始累加, 最后一字节是校验和
        checksum += static_cast<quint8>(frame[i]);
    }
    checksum &= 0xFF;  // 取低8位

    // qDebug() << "计算得到校验字:" << checksum;
    // qDebug() << "接收得到校验字:" << static_cast<quint8>(frame.back());

    return checksum == static_cast<quint8>(frame.back());
}


// 解析角度数据（BCD格式）
void serialPort::parseData(const QByteArray& Frame) {
    gyroData.frame.push_back(convertToComplement(Frame.mid(3,2)));
    gyroData.wx.push_back(convertToComplement(Frame.mid(5,3)));
    gyroData.wy.push_back(convertToComplement(Frame.mid(8,3)));
    gyroData.wz.push_back(convertToComplement(Frame.mid(11,3)));
    gyroData.temp.push_back(Frame.mid(14,2).toHex().toUInt(nullptr,16));

    // 输出解析结果
    // qDebug() << "frame:" << convertToComplement(Frame.mid(3,2));

    if(gyroData.frame.size() >= bufferSize){
        get_Bias_Drift();
        gyroData.wx.clear();
        gyroData.wy.clear();
        gyroData.wz.clear();
        gyroData.frame.clear();
        gyroData.temp.clear();
        gyroData.wx.resize(0);
        gyroData.wy.resize(0);
        gyroData.wz.resize(0);
        gyroData.frame.resize(0);
        gyroData.temp.resize(0);
    }

             // << "wx:"    << gyroData.wx.last()
             // << "wy:"    << gyroData.wy.last()
             // << "wz:"    << gyroData.wz.last()
             // << "temp:"  << gyroData.temp.last();
}

// 函数：将1-4字节大端补码转换为整数
qint32 serialPort::convertToComplement(const QByteArray& hexBytes) {
    int size = hexBytes.size();

    if (size == 1) {
        return static_cast<qint8>(hexBytes.at(0));  // 1字节
    } else if (size == 2) {
        qint16 value;
        memcpy(&value, hexBytes.constData(), sizeof(value));
        return qFromBigEndian(value);  // 2字节大端
    } else if (size == 3) {
        // 手动处理3字节数据
        qint32 value = 0;

        // 检查符号位（最高位）
        bool isNegative = hexBytes[0] & 0x80;

        if (isNegative) {
            // 负数：高8位填充0xFF
            value = 0xFF000000;
        }

        // 合并3字节到qint32（大端）
        value |= (static_cast<quint8>(hexBytes[0]) << 16);
        value |= (static_cast<quint8>(hexBytes[1]) << 8);
        value |= (static_cast<quint8>(hexBytes[2]));

        return value;
    } else if (size == 4) {
        qint32 value;
        memcpy(&value, hexBytes.constData(), sizeof(value));
        return qFromBigEndian(value);  // 4字节大端
    } else {
        qDebug() << "Unsupported byte size: " << size;
        return 0;
    }
}

void serialPort::get_Bias_Drift()
{
    // 求平均数
    float avg_ratex = calculateMean(gyroData.wx);
    float avg_ratey = calculateMean(gyroData.wy);
    float avg_ratez = calculateMean(gyroData.wz);
    float avg_frame = calculateMean(gyroData.frame);
    float avg_temp  = calculateMean(gyroData.temp);

    // qDebug() << "avg_frame: " << avg_frame;

    float std_ratex = calculateStandardDeviation(gyroData.wx);
    float std_ratey = calculateStandardDeviation(gyroData.wy);
    float std_ratez = calculateStandardDeviation(gyroData.wz);

    //更新行数计数器
    line_count++;
    int n_prev = line_count * bufferSize;

    // 计算新的加权平均值
    float new_avg_ratex, new_avg_ratey, new_avg_ratez;
    if (line_count > 1){
        new_avg_ratex = (avg_std_pre.prev_avg_ratex * (n_prev - bufferSize) + avg_ratex * bufferSize) / n_prev;
        new_avg_ratey = (avg_std_pre.prev_avg_ratey * (n_prev - bufferSize) + avg_ratey * bufferSize) / n_prev;
        new_avg_ratez = (avg_std_pre.prev_avg_ratez * (n_prev - bufferSize) + avg_ratez * bufferSize) / n_prev;
    } else{
        new_avg_ratex = avg_ratex;
        new_avg_ratey = avg_ratey;
        new_avg_ratez = avg_ratez;
    }

    // 计算新的加权标准差
    float new_std_ratex, new_std_ratey, new_std_ratez;
    if (line_count > 1){
        new_std_ratex = std::sqrt(((pow(avg_std_pre.prev_std_ratex, 2) + pow(avg_std_pre.prev_avg_ratex - new_avg_ratex, 2))
                                    * (n_prev - bufferSize) + pow(std_ratex, 2)) / n_prev);
        new_std_ratey = std::sqrt(((pow(avg_std_pre.prev_std_ratey, 2) + pow(avg_std_pre.prev_avg_ratey - new_avg_ratey, 2))
                                    * (n_prev - bufferSize) + pow(std_ratey, 2)) / n_prev);
        new_std_ratez = std::sqrt(((pow(avg_std_pre.prev_std_ratez, 2) + pow(avg_std_pre.prev_avg_ratez - new_avg_ratez, 2))
                                    * (n_prev - bufferSize) + pow(std_ratez, 2)) / n_prev);
    }else{
        new_std_ratex = std_ratex;
        new_std_ratey = std_ratey;
        new_std_ratez = std_ratez;
    }

    // // 输出解析结果
    // qDebug() << "biasX:"  << new_avg_ratex / scaleFactor * 3600.0
    //          << "biasY:"  << new_avg_ratey / scaleFactor * 3600.0
    //          << "biasZ:"  << new_avg_ratez / scaleFactor * 3600.0
    //          << "driftX:" << new_std_ratex / scaleFactor * 3600.0
    //          << "driftY:" << new_std_ratey / scaleFactor * 3600.0
    //          << "driftZ:" << new_std_ratez / scaleFactor * 3600.0;

    // 数据写入文件
    if(file){
        QTextStream out(file);
        out << avg_ratex << '\t'
            << avg_ratey << '\t'
            << avg_ratez << '\t'
            << avg_frame << '\t'
            << static_cast<int>(avg_temp)  << '\t'
            << static_cast<int>(avg_temp)  << '\t'
            << static_cast<int>(avg_temp)  << '\n';
    }

    // 发回主界面显示、画图
    emit SG_Send_Bias_Drift(id,
                            new_avg_ratex / scaleFactor * 3600.0,
                            new_avg_ratey / scaleFactor * 3600.0,
                            new_avg_ratez / scaleFactor * 3600.0,
                            new_std_ratex / scaleFactor * 3600.0,
                            new_std_ratey / scaleFactor * 3600.0,
                            new_std_ratez / scaleFactor * 3600.0,
                            avg_temp / 16);

    // 更新类属性
    avg_std_pre.prev_avg_ratex = new_avg_ratex;
    avg_std_pre.prev_avg_ratey = new_avg_ratey;
    avg_std_pre.prev_avg_ratez = new_avg_ratez;
    avg_std_pre.prev_std_ratex = new_std_ratex;
    avg_std_pre.prev_std_ratey = new_std_ratey;
    avg_std_pre.prev_std_ratez = new_std_ratez;

}

// 计算平均值
float serialPort::calculateMean(const QVector<float>& data) {
    if (data.isEmpty()) return 0.0f;
    float sum = std::accumulate(data.begin(), data.end(), 0.0f);
    return sum / data.size();
}

// 计算标准差
float serialPort::calculateStandardDeviation(const QVector<float>& data) {
    if (data.isEmpty()) return 0.0f;
    float mean = calculateMean(data);
    // 使用 accumulate 计算方差
    float variance = std::accumulate(data.begin(), data.end(), 0.0f,[mean](float acc, float value)
                                     {return acc + std::pow(value - mean, 2);}) / data.size();
    return std::sqrt(variance);
}

// 写数据到串口
qint64 serialPort::writeData(const QByteArray &data)
{
    if (serial && serial->isOpen()) {
        // 将数据写入串口，返回实际写入的字节数
        return serial->write(data);
    }
    else {
        // 如果串口未打开，输出调试信息，并返回 -1 表示写入失败
        qDebug() << "Port is not open.";
        return -1;
    }
}

// 打开串口的槽函数
void serialPort::SL_openPort()
{
    openPort();
}

void serialPort::SL_closePort()
{
    closePort();
}

// 读取串口数据的槽函数
void serialPort::SL_readyReadData()
{
    if(serial && serial->isOpen()){
        // 读取串口中接收到的所有数据，并通过信号发送出去
        doSolveData(serial->readAll());
    }
    else {
        // 如果串口未打开，输出调试信息
        qDebug() << "Port is not open.";
    }
}

// 定时发送指令采集数据
void serialPort::SL_timeout_TriggerDataAcquisition()
{
    // 发送数据到串口
    writeData(arrSend);
}



