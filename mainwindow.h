#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>
#include <QComboBox>
#include <QThread>
#include <utility>
#include "serialport.h"
#include "curveplot.h"

QT_BEGIN_NAMESPACE
namespace Ui {
class MainWindow;
}
QT_END_NAMESPACE

class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    MainWindow(QWidget *parent = nullptr);//开始
    ~MainWindow(); //结束

private:
    void initSerialPortClass();
    void flushPortName();
    void updateAvailablePorts(QComboBox* comboBox, int index);
    void cleanupPorts();

private:
    Ui::MainWindow *ui;
    QVector<std::pair<serialPort*, QThread*>>portThread;
    CurvePlot * curvePlot = nullptr;
    QTimer * timer = nullptr;
    // QTimer * timer2 = nullptr;

    int AcquisitionTimeTotal = 0;
    QElapsedTimer timerRecord; // 记录程序运行时间
    int OpenPortNums = 0;
    void closeEvent(QCloseEvent *event) override;

signals:
    void SG_openPort();
    void SG_closePort();
    void SG_Plot_Bias_Drift(int id,float biasX,float biasY,float biasZ,float driftX,float driftY,float driftZ,float temp);

private slots:
    void SL_Timeout();
    // void SL_Timeout2();
    void on_pushButton_updatePath_clicked();
    void on_radioButton_clicked(bool checked);
    void on_pushButton_flushPort_clicked();
    void on_pushButton_openPort_clicked();
    void on_pushButton_plotCurve_clicked();
    void on_pushButton_clearData_clicked();

public slots:
    void SL_Receive_Bias_Drift(int id,float biasX,float biasY,float biasZ,float driftX,float driftY,float driftZ,float temp);
//    void SL_OpenPortSucceed(int id);

};
#endif // MAINWINDOW_H
