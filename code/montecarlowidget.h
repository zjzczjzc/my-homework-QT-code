#ifndef MONTECARLOWIDGET_H
#define MONTECARLOWIDGET_H

#include <QWidget>
#include <QTimer>
#include <QPushButton>
#include <QSlider>
#include <QLabel>
#include <QPointF>
#include <vector>

class ErrorCurveWidget;

// ============================================================
// SimulationCanvas: 绘制正方形、内切圆及彩色落点
// ============================================================
class SimulationCanvas : public QWidget
{
    Q_OBJECT
public:
    explicit SimulationCanvas(QWidget *parent = nullptr);

    void setDataPtrs(const std::vector<QPointF> *inCircle,
                     const std::vector<QPointF> *outCircle,
                     int totalPoints);
    void setGeometryParams(double squareSize, double radius, const QPointF &center);

protected:
    void paintEvent(QPaintEvent *event) override;

private:
    const std::vector<QPointF> *m_inCircle  = nullptr;
    const std::vector<QPointF> *m_outCircle = nullptr;
    int    m_totalPoints = 0;
    double m_squareSize  = 0;
    double m_radius      = 0;
    QPointF m_center;
};

// ============================================================
// MonteCarloWidget: 主控制器，包含布局、控制和模拟逻辑
// ============================================================
class MonteCarloWidget : public QWidget
{
    Q_OBJECT
public:
    explicit MonteCarloWidget(QWidget *parent = nullptr);
    ~MonteCarloWidget();

private slots:
    void onGeneratePoints();
    void onStartResume();
    void onPause();
    void onReset();
    void onSpeedChanged(int value);

private:
    void setupUI();
    void updateStatisticsLabel();
    double estimatePi() const;
    void setRunning(bool running);
    void setPaused(bool paused);

    enum State { Idle, Running, Paused };
    State m_state = Idle;

    // 模拟数据
    QTimer *m_timer;
    std::vector<QPointF> m_inCirclePoints;
    std::vector<QPointF> m_outCirclePoints;
    int m_totalPoints  = 0;
    int m_batchSize    = 100;

    // UI
    SimulationCanvas  *m_simCanvas;
    ErrorCurveWidget  *m_errorCurve;
    QPushButton *m_btnStartResume;
    QPushButton *m_btnPause;
    QPushButton *m_btnReset;
    QSlider     *m_speedSlider;
    QLabel      *m_labelSpeed;
    QLabel      *m_labelStats;
};

#endif // MONTECARLOWIDGET_H
