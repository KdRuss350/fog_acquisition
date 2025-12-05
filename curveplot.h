#ifndef CURVEPLOT_H
#define CURVEPLOT_H

#include <QMainWindow>
#include "qcustomplot.h"

struct StruPlot2d{
    double min;
    double max;
    int maxCount;
};

namespace Ui {
class CurvePlot;
}

class CurvePlot : public QMainWindow
{
    Q_OBJECT

signals:

private slots:

    void on_comboBox_currentTextChanged(const QString &arg1);

    void on_pushButton_clear_clicked();

public slots:
    void SL_Plot_Bias_Drift(int id,float biasX,float biasY,float biasZ,float driftX,float driftY,float driftZ);

public:
    explicit CurvePlot(QWidget *parent = nullptr);
    ~CurvePlot();

private:
    void initUI();
    void initParams();
    void initPlot(QCustomPlot *customPlot, int index);
    void myPlot(QCustomPlot *chart, StruPlot2d &params, double data, int countIndex);
    void myPlotReset();
    void cleanUpPlot();

private:
    Ui::CurvePlot *ui;

    int countIndex;
    QStringList nameList;
    QVector<StruPlot2d> StruPlot2dBuff;
    QVector<QCustomPlot*> customPlotBuff;
};

#endif // CURVEPLOT_H
