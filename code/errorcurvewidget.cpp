#include "errorcurvewidget.h"
#include <QPainter>
#include <QPainterPath>
#include <QPaintEvent>
#include <QResizeEvent>
#include <QPalette>
#include <QFont>
#include <QtMath>
#include <algorithm>

ErrorCurveWidget::ErrorCurveWidget(QWidget *parent)
    : QWidget(parent)
    , m_maxSamples(100)
    , m_maxError(0.5)
{
    setMinimumSize(300, 250);
    setAutoFillBackground(true);
    QPalette pal = palette();
    pal.setColor(QPalette::Window, QColor(30, 30, 30));
    setPalette(pal);
}

void ErrorCurveWidget::addDataPoint(int sampleCount, double error)
{
    m_data.append(QPointF(static_cast<double>(sampleCount), error));
    m_maxSamples = qMax(m_maxSamples, sampleCount);
    m_maxError = qMax(m_maxError * 1.02, error * 1.1);
    if (m_maxError < 0.001) m_maxError = 0.001;
    update();
}

void ErrorCurveWidget::clearData()
{
    m_data.clear();
    m_maxSamples = 100;
    m_maxError = 0.5;
    update();
}

QRectF ErrorCurveWidget::plotArea() const
{
    return QRectF(MARGIN_LEFT, MARGIN_TOP,
                  width() - MARGIN_LEFT - MARGIN_RIGHT,
                  height() - MARGIN_TOP - MARGIN_BOTTOM);
}

QPointF ErrorCurveWidget::dataToPixel(double x, double y) const
{
    QRectF area = plotArea();
    double px = area.left() + (x / m_maxSamples) * area.width();
    double py = area.bottom() - (y / m_maxError) * area.height();
    return QPointF(px, py);
}

void ErrorCurveWidget::resizeEvent(QResizeEvent *event)
{
    QWidget::resizeEvent(event);
    update();
}

void ErrorCurveWidget::paintEvent(QPaintEvent *event)
{
    Q_UNUSED(event);
    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing, true);

    QRectF area = plotArea();

    // ---- 背景 ----
    painter.fillRect(rect(), QColor(30, 30, 30));

    // ---- 绘图区背景 ----
    painter.fillRect(area, QColor(22, 22, 28));

    // ---- 网格线 ----
    QPen gridPen(QColor(60, 60, 65), 1, Qt::DashLine);
    painter.setPen(gridPen);
    int hLines = 6;
    for (int i = 1; i < hLines; ++i) {
        double y = area.top() + area.height() * i / hLines;
        painter.drawLine(QPointF(area.left(), y), QPointF(area.right(), y));
    }
    int vLines = 5;
    for (int i = 1; i < vLines; ++i) {
        double x = area.left() + area.width() * i / vLines;
        painter.drawLine(QPointF(x, area.top()), QPointF(x, area.bottom()));
    }

    // ---- 坐标轴 ----
    QPen axisPen(QColor(160, 160, 160), 1.5);
    painter.setPen(axisPen);
    // Y轴
    painter.drawLine(QPointF(area.left(), area.top()), QPointF(area.left(), area.bottom()));
    // X轴
    painter.drawLine(QPointF(area.left(), area.bottom()), QPointF(area.right(), area.bottom()));

    // ---- Y轴刻度标签 ----
    QFont tickFont("Microsoft YaHei", 8);
    painter.setFont(tickFont);
    painter.setPen(QColor(180, 180, 180));
    for (int i = 0; i <= hLines; ++i) {
        double val = m_maxError * i / hLines;
        double y = area.bottom() - area.height() * i / hLines;
        QString label;
        if (val < 0.001)
            label = QString::number(val, 'e', 1);
        else if (val < 0.1)
            label = QString::number(val, 'f', 4);
        else
            label = QString::number(val, 'f', 3);
        painter.drawText(QRectF(0, y - 10, MARGIN_LEFT - 5, 20),
                         Qt::AlignRight | Qt::AlignVCenter, label);
    }

    // ---- X轴刻度标签 ----
    for (int i = 0; i <= vLines; ++i) {
        int val = m_maxSamples * i / vLines;
        double x = area.left() + area.width() * i / vLines;
        QString label;
        if (val >= 1000000)
            label = QString("%1M").arg(val / 1000000.0, 0, 'f', 1);
        else if (val >= 1000)
            label = QString("%1K").arg(val / 1000.0, 0, 'f', 1);
        else
            label = QString::number(val);
        painter.drawText(QRectF(x - 30, area.bottom() + 3, 60, 18),
                         Qt::AlignCenter, label);
    }

    // ---- 轴标题 ----
    QFont titleFont("Microsoft YaHei", 10);
    painter.setFont(titleFont);
    painter.setPen(QColor(200, 200, 200));

    // X轴标题
    painter.drawText(QRectF(area.left(), area.bottom() + 25,
                            area.width(), 20),
                     Qt::AlignCenter, QString::fromUtf8("样本数量 N"));

    // Y轴标题（旋转）
    painter.save();
    painter.translate(15, area.center().y());
    painter.rotate(-90);
    painter.drawText(QRectF(-50, -10, 100, 20),
                     Qt::AlignCenter, QString::fromUtf8("绝对误差"));
    painter.restore();

    // ---- 0误差参考线 ----
    QPen refPen(QColor(255, 255, 0, 60), 1, Qt::DashLine);
    painter.setPen(refPen);
    double y0 = area.bottom();
    painter.drawLine(QPointF(area.left(), y0), QPointF(area.right(), y0));

    // ---- 标题 ----
    QFont headerFont("Microsoft YaHei", 9, QFont::Bold);
    painter.setFont(headerFont);
    painter.setPen(QColor(180, 180, 180));
    painter.drawText(QRectF(area.left(), 2, area.width(), MARGIN_TOP - 2),
                     Qt::AlignCenter, QString::fromUtf8("误差收敛曲线"));

    // ---- 误差曲线 ----
    if (m_data.size() < 2) return;

    QPen curvePen(QColor(0, 230, 120), 2);
    curvePen.setJoinStyle(Qt::RoundJoin);
    painter.setPen(curvePen);

    QPainterPath path;
    bool first = true;
    for (const auto &pt : m_data) {
        QPointF pixel = dataToPixel(pt.x(), pt.y());
        if (first) {
            path.moveTo(pixel);
            first = false;
        } else {
            path.lineTo(pixel);
        }
    }
    painter.drawPath(path);

    // ---- 当前值标记 ----
    const auto &last = m_data.last();
    QPointF lastPixel = dataToPixel(last.x(), last.y());
    painter.setBrush(QColor(0, 230, 120));
    painter.setPen(Qt::NoPen);
    painter.drawEllipse(lastPixel, 4, 4);

    // 当前误差值文字
    QFont valFont("Microsoft YaHei", 9);
    painter.setFont(valFont);
    painter.setPen(QColor(0, 230, 120));
    double errVal = last.y();
    QString errText;
    if (errVal < 0.001)
        errText = QString::number(errVal, 'e', 2);
    else
        errText = QString::number(errVal, 'f', 5);
    painter.drawText(QRectF(lastPixel.x() - 50, lastPixel.y() - 22, 100, 18),
                     Qt::AlignCenter, errText);
}
