#include "curveplot.h"
#include "ui_curveplot.h"

CurvePlot::CurvePlot(QWidget *parent)
    : QMainWindow(parent)
    , ui(new Ui::CurvePlot)
{
    ui->setupUi(this);

    // initUI();
    initParams();
}

CurvePlot::~CurvePlot()
{
    delete ui;

    cleanUpPlot();
}

void CurvePlot::initUI(){
    // 1. 设置combobox当前显示内容居中
    ui->comboBox->setEditable(true);  // 允许编辑以便获取 lineEdit 控件
    ui->comboBox->lineEdit()->setAlignment(Qt::AlignCenter);  // 设置当前内容居中
    ui->comboBox->setEditable(false);  // 再次设置为不可编辑（可选）

    // 2. 设置combobox下拉框内容居中
    QStandardItemModel *model = qobject_cast<QStandardItemModel*>(ui->comboBox->model());
    for (int i = 0; i < model->rowCount(); ++i) {
        QStandardItem *item = model->item(i);
        if (item) {
            item->setTextAlignment(Qt::AlignCenter);
        }
    }
}

void CurvePlot::initParams()
{
    // 1.设置nameList内容，与UI控件的后缀对应
    nameList.clear();
    nameList << "biasX"  << "biasY"  << "biasZ"
             << "driftX" << "driftY" << "driftZ";

    // 2.设置曲线的计数值、最大值和最小值
    countIndex = 0;
    StruPlot2dBuff.resize(6);
    for(int i = 0; i < 6; i++){
        StruPlot2dBuff[i].min = -1;
        StruPlot2dBuff[i].max = 1;
        StruPlot2dBuff[i].maxCount = 50;
    }

    // 3.设置6个customPlot
    cleanUpPlot();
    for(int i = 0; i < 6; i++) {
        // 赋值, 将类对象和类ui对象绑定
        QCustomPlot *customPlot = this->findChild<QCustomPlot*>(QString("customPlot_%1").arg(nameList[i]));
        initPlot(customPlot, i);
        customPlotBuff.push_back(customPlot);
    }
}

/**
 * @brief CurvePlot::initPlot
 * @abstract 初始化customPlot,添加曲线
 */
void CurvePlot::initPlot(QCustomPlot *customPlot, int index)
{
    // 赋值
    QString name = nameList[index];

    // 画笔,用于设置曲线颜色
    QPen pen;
    pen.setColor(QColor(0,0,0));

    customPlot->legend->setVisible(false);

    //添加1条曲线，
    customPlot->addGraph();
    customPlot->graph(0)->setPen(pen);       // 将用于在图表上绘制点的笔设置为pen。如果未定义笔，则使用图表主题中的笔。给曲线增加pen
    customPlot->graph(0)->setVisible(false); // 设置可见性
    customPlot->graph(0)->setName(name);     // 曲线名字
    customPlot->legend->itemWithPlottable(customPlot->graph(0))->setVisible(false); // 设置图例

    // 边框右侧和上侧均显示刻度线，但不显示刻度值:
    // (参见 QCPAxisRect::setupFullAxesBox for a quicker method to do this)
    customPlot->xAxis2->setVisible(false);
    customPlot->xAxis2->setTickLabels(false);
    customPlot->yAxis2->setVisible(false);
    customPlot->yAxis2->setTickLabels(false);
    customPlot->yAxis->setRange(StruPlot2dBuff[index].min, StruPlot2dBuff[index].max);
    customPlot->xAxis->setRange(0, StruPlot2dBuff[index].maxCount);

    // 让左边和下边轴与上边和右边同步改变范围
    connect(customPlot->xAxis, SIGNAL(rangeChanged(QCPRange)), customPlot->xAxis2, SLOT(setRange(QCPRange)));
    connect(customPlot->yAxis, SIGNAL(rangeChanged(QCPRange)), customPlot->yAxis2, SLOT(setRange(QCPRange)));
    // connect(customPlot, SIGNAL(selectionChangedByUser()), this, SLOT(selectionChanged()));

    // 支持鼠标拖拽轴的范围、滚动缩放轴的范围，左键点选图层（每条曲线独占一个图层）
    // customPlot->setInteractions(QCP::iRangeDrag | QCP::iRangeZoom | QCP::iSelectAxes |
    //                             QCP::iSelectLegend | QCP::iSelectPlottables);
    customPlot->legend->setBrush(QBrush(Qt::transparent));//设置图例透明无边框
    customPlot->legend->setBorderPen(Qt::NoPen);//设置图例无边框

    //设置背景透明
    customPlot->setBackground(Qt::transparent);
    customPlot->setStyleSheet("background: transparent;");

    //设置坐标文本颜色
    customPlot->xAxis->setTickLabelColor(Qt::black);
    customPlot->yAxis->setTickLabelColor(Qt::black);

    //设置坐标名称文本颜色
    customPlot->xAxis->setLabelColor(Qt::black);
    customPlot->yAxis->setLabelColor(Qt::black);

    //设置坐标轴颜色
    customPlot->xAxis->setBasePen(QPen(Qt::black));
    customPlot->xAxis->setTickPen(QPen(Qt::black));
    customPlot->xAxis->setSubTickPen(QPen(Qt::black));

    customPlot->yAxis->setBasePen(QPen(Qt::black));
    customPlot->yAxis->setTickPen(QPen(Qt::black));
    customPlot->yAxis->setSubTickPen(QPen(Qt::black));
}

void CurvePlot::cleanUpPlot(){
    for (auto& customPlot : customPlotBuff) {
        if (customPlot) {
            customPlot->deleteLater();
            customPlot = nullptr;
        }
    }
    customPlotBuff.clear();
    customPlotBuff.resize(0);
}

// 曲线绘图更新
void CurvePlot::myPlot(QCustomPlot *chart, StruPlot2d &params, double data, int countIndex)
{
    /**实时调整Y坐标轴范围**/
    if(data > params.max || data < params.min){
        if(data > params.max){ params.max = data + 1; }
        if(data < params.min){ params.min = data - 1; }
        chart->yAxis->setRange(params.min, params.max);//实时调整Y轴的显示范围
    }

    /**绘制曲线**/
    chart->graph(0)->addData(countIndex, data); // 将数据添加到曲线上
    
    // if(chart->graph(0)->data()->size() >= params.maxCount){
    //     //chart->graph(0)->data()->removeBefore(countIndex-params.maxCount); // 移除曲线上旧点
    //     chart->xAxis->setRange(countIndex-params.maxCount, countIndex); // 实时调整X轴的显示范围
    // }

    // 添加新的X轴范围设置，显示所有数据
    chart->xAxis->setRange(0, countIndex + 10);

    /**刷新曲线**/
    chart->graph(0)->setVisible(true);
    chart->replot();
}

//重新绘图
void CurvePlot::myPlotReset()
{
    countIndex = 0;
    for(int i = 0; i < 6; i++){
        StruPlot2dBuff[i].min = -1;
        StruPlot2dBuff[i].max = 1;
        StruPlot2dBuff[i].maxCount = 50;
    }

    for(int i = 0; i < 6; i++) {
        customPlotBuff[i]->graph(0)->setData(QVector<double>(), QVector<double>());
        customPlotBuff[i]->xAxis->setRange(0, StruPlot2dBuff[i].maxCount);
        customPlotBuff[i]->yAxis->setRange(StruPlot2dBuff[i].min, StruPlot2dBuff[i].max);
        customPlotBuff[i]->graph(0)->setVisible(false);
        customPlotBuff[i]->replot();
    }
}

void CurvePlot::SL_Plot_Bias_Drift(int id,float biasX,float biasY,float biasZ,float driftX,float driftY,float driftZ)
{
    if(id == ui->comboBox->currentText().toInt()){
        myPlot(customPlotBuff[0], StruPlot2dBuff[0], biasX,  countIndex);
        myPlot(customPlotBuff[1], StruPlot2dBuff[1], biasY,  countIndex);
        myPlot(customPlotBuff[2], StruPlot2dBuff[2], biasZ,  countIndex);
        myPlot(customPlotBuff[3], StruPlot2dBuff[3], driftX, countIndex);
        myPlot(customPlotBuff[4], StruPlot2dBuff[4], driftY, countIndex);
        myPlot(customPlotBuff[5], StruPlot2dBuff[5], driftZ, countIndex);
        countIndex++;
    }
}

// comboBox内容改变,改变画图对象
void CurvePlot::on_comboBox_currentTextChanged(const QString &arg1)
{
    myPlotReset();
}


void CurvePlot::on_pushButton_clear_clicked()
{
    myPlotReset();
}
