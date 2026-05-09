#include "montecarlowidget.h"
#include "errorcurvewidget.h"
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QPainter>
#include <QPaintEvent>
#include <QPalette>
#include <QRandomGenerator>
#include <QtMath>
#include <cmath>

// ============================================================
// SimulationCanvas 实现
// ============================================================

SimulationCanvas::SimulationCanvas(QWidget *parent)
    : QWidget(parent)
{
    setMinimumSize(400, 350);
    setAutoFillBackground(true);
    QPalette pal = palette();
    pal.setColor(QPalette::Window, QColor(30, 30, 30));
    setPalette(pal);
}

void SimulationCanvas::setDataPtrs(const std::vector<QPointF> *inCircle,
                                   const std::vector<QPointF> *outCircle,
                                   int totalPoints)
{
    m_inCircle    = inCircle;
    m_outCircle   = outCircle;
    m_totalPoints = totalPoints;
    update();
}

void SimulationCanvas::setGeometryParams(double squareSize, double radius,
                                          const QPointF &center)
{
    m_squareSize = squareSize;
    m_radius     = radius;
    m_center     = center;
    update();
}

void SimulationCanvas::paintEvent(QPaintEvent *event)
{
    Q_UNUSED(event);
    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing, true);

    painter.fillRect(rect(), QColor(30, 30, 30));

    if (m_radius <= 0) return;

    double left = m_center.x() - m_radius;
    double top  = m_center.y() - m_radius;

    // ---- 绘制正方形 ----
    QPen squarePen(QColor(200, 200, 200), 2);
    painter.setPen(squarePen);
    painter.setBrush(QColor(50, 50, 55));
    painter.drawRect(QRectF(left, top, m_squareSize, m_squareSize));

    // ---- 绘制内切圆 ----
    QPen circlePen(QColor(255, 215, 0), 2);
    painter.setPen(circlePen);
    painter.setBrush(Qt::NoBrush);
    painter.drawEllipse(m_center, m_radius, m_radius);

    // ---- 绘制落点 ----
    double pointSize = qMax(1.5, m_radius / 200.0);

    // 圆外点（红色）
    if (m_outCircle) {
        painter.setPen(Qt::NoPen);
        painter.setBrush(QColor(255, 80, 80, 120));
        for (const auto &pt : *m_outCircle) {
            QPointF drawPt(m_center.x() + pt.x(), m_center.y() + pt.y());
            painter.drawEllipse(drawPt, pointSize, pointSize);
        }
    }

    // 圆内点（蓝色）- 后画，在上层
    if (m_inCircle) {
        painter.setPen(Qt::NoPen);
        painter.setBrush(QColor(0, 180, 255, 130));
        for (const auto &pt : *m_inCircle) {
            QPointF drawPt(m_center.x() + pt.x(), m_center.y() + pt.y());
            painter.drawEllipse(drawPt, pointSize, pointSize);
        }
    }

    // ---- 顶部标题 ----
    painter.setPen(QColor(200, 200, 200));
    QFont titleFont("Microsoft YaHei", 11, QFont::Bold);
    painter.setFont(titleFont);
    painter.drawText(QRectF(0, 5, width(), 25),
                     Qt::AlignCenter,
                     QString::fromUtf8("蒙特卡洛方法 — 投点模拟"));
}

// ============================================================
// MonteCarloWidget 实现
// ============================================================

MonteCarloWidget::MonteCarloWidget(QWidget *parent)
    : QWidget(parent)
    , m_timer(new QTimer(this))
{
    setWindowTitle(QStringLiteral("蒙特卡洛方法估算 π — 教学演示"));
    setMinimumSize(900, 550);

    m_inCirclePoints.reserve(500000);
    m_outCirclePoints.reserve(500000);

    connect(m_timer, &QTimer::timeout, this, &MonteCarloWidget::onGeneratePoints);

    setupUI();

    // 初始状态
    setRunning(false);
    setPaused(false);
}

MonteCarloWidget::~MonteCarloWidget()
{
}

void MonteCarloWidget::setupUI()
{
    // ---- 外层垂直布局 ----
    auto *vbox = new QVBoxLayout(this);
    vbox->setContentsMargins(8, 8, 8, 8);
    vbox->setSpacing(6);

    // ---- 上半部分：SimulationCanvas + ErrorCurveWidget ----
    auto *hboxTop = new QHBoxLayout;
    hboxTop->setSpacing(6);

    m_simCanvas = new SimulationCanvas(this);
    m_errorCurve = new ErrorCurveWidget(this);
    hboxTop->addWidget(m_simCanvas, 6);   // 60% 宽度
    hboxTop->addWidget(m_errorCurve, 4);  // 40% 宽度

    vbox->addLayout(hboxTop, 1); // stretch=1，占据主要空间

    // ---- 下半部分：控制栏 ----
    auto *hboxCtrl = new QHBoxLayout;
    hboxCtrl->setSpacing(10);

    // 开始/继续按钮
    m_btnStartResume = new QPushButton(QString::fromUtf8("开始"), this);
    m_btnStartResume->setMinimumWidth(80);
    m_btnStartResume->setStyleSheet(
        "QPushButton { background-color: #2d8c3a; color: white; border: none; "
        "padding: 6px 16px; border-radius: 4px; font-size: 13px; }"
        "QPushButton:hover { background-color: #35a345; }"
        "QPushButton:disabled { background-color: #444; color: #888; }");
    connect(m_btnStartResume, &QPushButton::clicked,
            this, &MonteCarloWidget::onStartResume);

    // 暂停按钮
    m_btnPause = new QPushButton(QString::fromUtf8("暂停"), this);
    m_btnPause->setMinimumWidth(80);
    m_btnPause->setStyleSheet(
        "QPushButton { background-color: #c78b1a; color: white; border: none; "
        "padding: 6px 16px; border-radius: 4px; font-size: 13px; }"
        "QPushButton:hover { background-color: #e09d20; }"
        "QPushButton:disabled { background-color: #444; color: #888; }");
    connect(m_btnPause, &QPushButton::clicked,
            this, &MonteCarloWidget::onPause);

    // 重置按钮
    m_btnReset = new QPushButton(QString::fromUtf8("重置"), this);
    m_btnReset->setMinimumWidth(80);
    m_btnReset->setStyleSheet(
        "QPushButton { background-color: #8c3a3a; color: white; border: none; "
        "padding: 6px 16px; border-radius: 4px; font-size: 13px; }"
        "QPushButton:hover { background-color: #a34545; }"
        "QPushButton:disabled { background-color: #444; color: #888; }");
    connect(m_btnReset, &QPushButton::clicked,
            this, &MonteCarloWidget::onReset);

    // 分隔
    hboxCtrl->addStretch(1);

    // 速度标签
    auto *speedTitle = new QLabel(QString::fromUtf8("速度:"), this);
    speedTitle->setStyleSheet("color: #ccc; font-size: 13px;");

    // 速度滑块 范围 [1, 20]，默认值 10 → 100点/帧
    m_speedSlider = new QSlider(Qt::Horizontal, this);
    m_speedSlider->setRange(1, 20);
    m_speedSlider->setValue(10);
    m_speedSlider->setFixedWidth(150);
    m_speedSlider->setStyleSheet(
        "QSlider::groove:horizontal { background: #444; height: 6px; border-radius: 3px; }"
        "QSlider::handle:horizontal { background: #ddd; width: 16px; margin: -5px 0; "
        "border-radius: 8px; }"
        "QSlider::sub-page:horizontal { background: #2d8c3a; border-radius: 3px; }");
    connect(m_speedSlider, &QSlider::valueChanged,
            this, &MonteCarloWidget::onSpeedChanged);

    m_labelSpeed = new QLabel(QString::fromUtf8("中速"), this);
    m_labelSpeed->setStyleSheet("color: #bbb; font-size: 12px;");
    m_labelSpeed->setFixedWidth(40);

    // 分隔
    hboxCtrl->addStretch(1);

    // 统计标签
    m_labelStats = new QLabel(QString::fromUtf8("点击「开始」启动模拟"), this);
    m_labelStats->setStyleSheet("color: #ddd; font-size: 13px; "
                                "background: #222; padding: 4px 12px; "
                                "border-radius: 4px;");

    // 组装控制栏
    hboxCtrl->addWidget(m_btnStartResume);
    hboxCtrl->addWidget(m_btnPause);
    hboxCtrl->addWidget(m_btnReset);
    hboxCtrl->addStretch(1);
    hboxCtrl->addWidget(speedTitle);
    hboxCtrl->addWidget(m_speedSlider);
    hboxCtrl->addWidget(m_labelSpeed);
    hboxCtrl->addStretch(1);
    hboxCtrl->addWidget(m_labelStats);

    vbox->addLayout(hboxCtrl, 0); // stretch=0，固定高度

    setLayout(vbox);
}

void MonteCarloWidget::setRunning(bool running)
{
    if (running) {
        m_state = Running;
        m_timer->start(50);
        m_btnStartResume->setText(QString::fromUtf8("投点中"));
        m_btnStartResume->setEnabled(false);
        m_btnPause->setEnabled(true);
        m_btnReset->setEnabled(true);
    } else {
        if (m_state == Running) {
            m_timer->stop();
        }
        m_btnStartResume->setEnabled(true);
        m_btnPause->setEnabled(false);
        m_btnReset->setEnabled(m_totalPoints > 0);
    }
}

void MonteCarloWidget::setPaused(bool paused)
{
    if (paused) {
        m_state = Paused;
        m_timer->stop();
        m_btnStartResume->setText(QString::fromUtf8("继续"));
        m_btnStartResume->setEnabled(true);
        m_btnPause->setEnabled(false);
        m_btnReset->setEnabled(true);
    }
}

// ---- 槽函数 ----

void MonteCarloWidget::onStartResume()
{
    if (m_state == Idle) {
        // 首次开始：更新 SimCanvas 几何参数
        QRectF simRect = m_simCanvas->rect();
        double availW = simRect.width();
        double availH = simRect.height() - 10;
        double sqSize = qMin(availW, availH) * 0.88;
        double radius = sqSize / 2.0;
        QPointF center(simRect.width() / 2.0, (simRect.height() - 10) / 2.0);

        m_simCanvas->setGeometryParams(sqSize, radius, center);
    }
    setRunning(true);
}

void MonteCarloWidget::onPause()
{
    setPaused(true);
}

void MonteCarloWidget::onReset()
{
    m_timer->stop();
    m_inCirclePoints.clear();
    m_outCirclePoints.clear();
    m_totalPoints = 0;
    m_errorCurve->clearData();
    m_simCanvas->setDataPtrs(&m_inCirclePoints, &m_outCirclePoints, 0);
    m_state = Idle;
    setRunning(false);
    setPaused(false);
    m_labelStats->setText(QString::fromUtf8("点击「开始」启动模拟"));
    m_btnStartResume->setText(QString::fromUtf8("开始"));
    m_btnReset->setEnabled(false);
}

void MonteCarloWidget::onSpeedChanged(int value)
{
    // value 1-20，映射为每帧点数 10-200
    m_batchSize = value * 10;

    QString speedText;
    if (value <= 5)
        speedText = QString::fromUtf8("很慢");
    else if (value <= 9)
        speedText = QString::fromUtf8("慢速");
    else if (value <= 12)
        speedText = QString::fromUtf8("中速");
    else if (value <= 16)
        speedText = QString::fromUtf8("快速");
    else
        speedText = QString::fromUtf8("极速");

    m_labelSpeed->setText(speedText);
}

void MonteCarloWidget::onGeneratePoints()
{
    QRandomGenerator *rng = QRandomGenerator::global();

    // 需要从 simCanvas 获取当前几何参数
    QRectF simRect = m_simCanvas->rect();
    double availW = simRect.width();
    double availH = simRect.height() - 10;
    double sqSize = qMin(availW, availH) * 0.88;
    double radius = sqSize / 2.0;
    QPointF center(simRect.width() / 2.0, (simRect.height() - 10) / 2.0);

    for (int i = 0; i < m_batchSize; ++i) {
        double x = (rng->generateDouble() * 2.0 - 1.0) * radius;
        double y = (rng->generateDouble() * 2.0 - 1.0) * radius;
        QPointF pt(x, y);

        if (x * x + y * y <= radius * radius) {
            m_inCirclePoints.push_back(pt);
        } else {
            m_outCirclePoints.push_back(pt);
        }
    }

    m_totalPoints += m_batchSize;

    // 更新画布（传指针，不拷贝）
    m_simCanvas->setGeometryParams(sqSize, radius, center);
    m_simCanvas->setDataPtrs(&m_inCirclePoints, &m_outCirclePoints, m_totalPoints);

    // 每 batch 记录一次误差
    double error = qAbs(estimatePi() - M_PI);
    m_errorCurve->addDataPoint(m_totalPoints, error);

    // 更新统计标签
    updateStatisticsLabel();
}

double MonteCarloWidget::estimatePi() const
{
    int inCount = static_cast<int>(m_inCirclePoints.size());
    if (m_totalPoints == 0) return 0.0;
    return 4.0 * inCount / m_totalPoints;
}

void MonteCarloWidget::updateStatisticsLabel()
{
    int inCount = static_cast<int>(m_inCirclePoints.size());
    int outCount = static_cast<int>(m_outCirclePoints.size());
    double piEst = estimatePi();
    double relErr = qAbs(piEst - M_PI) / M_PI * 100.0;

    QString text = QStringLiteral(
        "总点数: %1  |  圆内: %2  圆外: %3  |  "
        "π ≈ %4  |  误差: %5%")
        .arg(m_totalPoints)
        .arg(inCount)
        .arg(outCount)
        .arg(piEst, 0, 'f', 8)
        .arg(relErr, 0, 'f', 5);

    m_labelStats->setText(text);
}
