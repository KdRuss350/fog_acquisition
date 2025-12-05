#include "mainwindow.h"
#include "ui_mainwindow.h"
#include <QDebug>
#include <QMessageBox>
#include <QFileDialog>

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
    , ui(new Ui::MainWindow)
{
    ui->setupUi(this);
    ui->textEdit->insertPlainText(QString(SavePath));
    flushPortName();
    timerRecord.start();
    timer = new QTimer(this);
    // timer2 = new QTimer(this);
    connect(timer, &QTimer::timeout, this, &MainWindow::SL_Timeout);
    // connect(timer2, &QTimer::timeout, this, &MainWindow::SL_Timeout2);
}

MainWindow::~MainWindow()
{
    delete ui;
    cleanupPorts();
}

// 初始化串口线程类
void MainWindow::initSerialPortClass()
{
    cleanupPorts();

    AcquisitionTimeTotal = ui->lineEdit_AcquisitionTime->text().toInt();
    timerRecord.restart();
    timer->start(1000);
    // timer2->start(1000);

    for(int i = 0;i < 8; i++){
        // 获取数据
        QString portName = this->findChild<QComboBox*>(QString("comboBox_portName_%1").arg(i+1))->currentText();
        if(portName == "" || portName == "NONE") {
            qDebug()<<QString("陀螺%1的串口号为空").arg(i+1);
            continue;
        }
        int freq = ui->lineEdit_freq->text().toInt();
        int bufferSize = ui->lineEdit_bufferSize->text().toInt();
        double scaleFactor = ui->lineEdit_scaleFactor->text().toDouble();
        QString path;
        if(ui->radioButton->isChecked()){
            path = ui->textEdit->toPlainText();
        }else{
            path = "";
        }

        // 构建对象
        serialPort *m_serialPort = new serialPort(i+1, portName, freq, bufferSize, scaleFactor, path);
        QThread *thread = new QThread;
        m_serialPort->moveToThread(thread);
        thread->start();

        // 信号与槽
        connect(this, &MainWindow::SG_openPort, m_serialPort, &serialPort::SL_openPort);
        connect(this, &MainWindow::SG_closePort, m_serialPort, &serialPort::SL_closePort);
//        connect(m_serialPort, &serialPort::SG_OpenPortSucceed, this, &MainWindow::SL_OpenPortSucceed);
        connect(m_serialPort, &serialPort::SG_Send_Bias_Drift, this, &MainWindow::SL_Receive_Bias_Drift);

        emit SG_openPort();
        portThread.push_back(std::pair<serialPort *, QThread *>(m_serialPort, thread));

        OpenPortNums++;
    }

    if(OpenPortNums == 0){
        QMessageBox::critical(this, "OpenPort", "Open Port Error!");
    }else{
        QMessageBox::information(this, "OpenPort", QString("Open Port Nums: %1!").arg(OpenPortNums));
    }
}

// 刷新串口名称
void MainWindow::flushPortName(){
    updateAvailablePorts(ui->comboBox_portName_1,0);
    updateAvailablePorts(ui->comboBox_portName_2,0);
    updateAvailablePorts(ui->comboBox_portName_3,0);
    updateAvailablePorts(ui->comboBox_portName_4,0);
    updateAvailablePorts(ui->comboBox_portName_5,0);
    updateAvailablePorts(ui->comboBox_portName_6,0);
    updateAvailablePorts(ui->comboBox_portName_7,0);
    updateAvailablePorts(ui->comboBox_portName_8,0);
}

// 自动检测串口号
void MainWindow::updateAvailablePorts(QComboBox* comboBox, int index) {
    comboBox->clear(); // 清空当前的项目

    comboBox->addItem("NONE");
    QList<QSerialPortInfo> availablePorts = QSerialPortInfo::availablePorts();
    if (!availablePorts.isEmpty()) {
        for (const QSerialPortInfo& portInfo : availablePorts) {
            comboBox->addItem(portInfo.portName());
        }
        comboBox->setCurrentIndex(index);       // 设置默认选择的串口号为第一个
    }
}

// 释放串口和线程指针对象
void MainWindow::cleanupPorts(){
    // 停止更新时间
    timer->stop();
    // timer2->stop();
    ui->lineEdit_CollectedTime->setText("0");

    OpenPortNums = 0;
    for (auto& pair : portThread) {
        if (pair.first) {
            emit SG_closePort();
            pair.first->deleteLater();
        }
        if (pair.second) {
            pair.second->quit();
            pair.second->wait();
            pair.second->deleteLater();
        }
    }
    portThread.clear();
    portThread.resize(0);
    qDebug() << "All serial ports and threads have been cleaned up.";
}

// 更新采集时间
void MainWindow::SL_Timeout()
{
    qint64 elapsedTime = timerRecord.nsecsElapsed(); // 获取ns级的时间差
    double ts = double(elapsedTime)/double(1e9);      // 转为s
    ui->lineEdit_CollectedTime->setText(QString::number(ts,'f',0));
    if(ts >= AcquisitionTimeTotal){
        this->on_pushButton_openPort_clicked();
    }
}

// // 更新采集时间
// void MainWindow::SL_Timeout2()
// {
//     // qint64 elapsedTime = timerRecord.nsecsElapsed(); // 获取ns级的时间差
//     // double ts = double(elapsedTime)/double(1e9);      // 转为s
//     // ui->lineEdit_CollectedTime->setText(QString::number(ts,'f',0));
// }

// 更改文件保存路径
void MainWindow::on_pushButton_updatePath_clicked()
{
    // 打开文件夹选择对话框，默认路径为 xlsxPath
    QString folderPath = QFileDialog::getExistingDirectory(
        this,                                // 父窗口
        "Select a Folder",                   // 对话框标题
        QString(SavePath),                   // 默认打开的目录
        QFileDialog::ShowDirsOnly | QFileDialog::DontResolveSymlinks  // 选项，仅显示文件夹
        );
    if(folderPath != ""){
        ui->textEdit->clear();
        ui->textEdit->insertPlainText(folderPath);
    }
}

// 选择保存文件
void MainWindow::on_radioButton_clicked(bool checked)
{
    if(checked){
        if(ui->textEdit->toPlainText() == tr("")){
            QMessageBox::information(this, "RadioButton Select", "Please select savePath!");
            ui->radioButton->setChecked(false);
        }
    }
}

// 刷新串口
void MainWindow::on_pushButton_flushPort_clicked()
{
    flushPortName();
}

// 打开串口采集数据
void MainWindow::on_pushButton_openPort_clicked()
{
    if(ui->pushButton_openPort->text() == "采集开始") {
        qDebug() << "Main in thread:" << QThread::currentThread();
        initSerialPortClass();
        ui->pushButton_openPort->setText("采集结束");
    }else {
        cleanupPorts();
        ui->pushButton_openPort->setText("采集开始");
        QMessageBox::information(this, tr("Data Capturing"), tr("The data acquisition is over."));
    }
}

// 画图
void MainWindow::on_pushButton_plotCurve_clicked()
{
    if(curvePlot){
        curvePlot->disconnect();
        curvePlot->deleteLater();
        curvePlot = nullptr;
    }
    curvePlot = new CurvePlot;
    connect(this, &MainWindow::SG_Plot_Bias_Drift, curvePlot, &CurvePlot::SL_Plot_Bias_Drift);
    curvePlot->show();
}

// 清除LineEdit数据
void MainWindow::on_pushButton_clearData_clicked()
{
    for(int i = 1; i <= 8 ; i++)//i表陀螺仪代号
    {
        this->findChild<QLineEdit*>(QString("lineEdit_biasX_%1").arg(i))->clear();
        this->findChild<QLineEdit*>(QString("lineEdit_biasY_%1").arg(i))->clear();
        this->findChild<QLineEdit*>(QString("lineEdit_biasZ_%1").arg(i))->clear();
        this->findChild<QLineEdit*>(QString("lineEdit_driftX_%1").arg(i))->clear();
        this->findChild<QLineEdit*>(QString("lineEdit_driftY_%1").arg(i))->clear();
        this->findChild<QLineEdit*>(QString("lineEdit_driftZ_%1").arg(i))->clear();
        this->findChild<QLineEdit*>(QString("lineEdit_temp_%1").arg(i))->clear();
    }
}

//void MainWindow::SL_OpenPortSucceed(int id)
//{
//    qDebug() << "OpenPortNums:" << OpenPortNums;
//}

// 接收处理后的数据
void MainWindow::SL_Receive_Bias_Drift(int id, float biasX, float biasY, float biasZ,
                                       float driftX, float driftY, float driftZ, float temp)
{
    this->findChild<QLineEdit*>(QString("lineEdit_biasX_%1").arg(id))->setText(QString::number(biasX,'f',4));
    this->findChild<QLineEdit*>(QString("lineEdit_biasY_%1").arg(id))->setText(QString::number(biasY,'f',4));
    this->findChild<QLineEdit*>(QString("lineEdit_biasZ_%1").arg(id))->setText(QString::number(biasZ,'f',4));
    this->findChild<QLineEdit*>(QString("lineEdit_driftX_%1").arg(id))->setText(QString::number(driftX,'f',4));
    this->findChild<QLineEdit*>(QString("lineEdit_driftY_%1").arg(id))->setText(QString::number(driftY,'f',4));
    this->findChild<QLineEdit*>(QString("lineEdit_driftZ_%1").arg(id))->setText(QString::number(driftZ,'f',4));
    this->findChild<QLineEdit*>(QString("lineEdit_temp_%1").arg(id))->setText(QString::number(temp,'f',4));
    emit SG_Plot_Bias_Drift(id, biasX, biasY, biasZ,
                            driftX, driftY, driftZ, temp);
}


void MainWindow::closeEvent(QCloseEvent *event)
{
    // 弹出提示框，询问用户是否确认关闭
    QMessageBox::StandardButton reply = QMessageBox::question(this, "Exit", "确认退出?",
                                                              QMessageBox::Yes | QMessageBox::No, QMessageBox::No);

    if (reply == QMessageBox::Yes) {
        // 如果选择是，关闭窗口
        event->accept();
    } else {
        // 如果选择否，阻止关闭
        event->ignore();
    }
}
