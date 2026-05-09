#ifndef ERRORCURVEWIDGET_H
#define ERRORCURVEWIDGET_H

#include <QWidget>
#include <QVector>
#include <QPointF>

class ErrorCurveWidget : public QWidget
{
    Q_OBJECT

public:
    explicit ErrorCurveWidget(QWidget *parent = nullptr);

    void addDataPoint(int sampleCount, double error);
    void clearData();

protected:
    void paintEvent(QPaintEvent *event) override;
    void resizeEvent(QResizeEvent *event) override;

private:
    QVector<QPointF> m_data;    // (样本数, 绝对误差)
    int m_maxSamples;
    double m_maxError;

    // 边距
    enum { MARGIN_LEFT   = 65,
           MARGIN_RIGHT  = 25,
           MARGIN_TOP    = 20,
           MARGIN_BOTTOM = 50 };

    QRectF plotArea() const;
    QPointF dataToPixel(double sampleCount, double error) const;
};

#endif // ERRORCURVEWIDGET_H
