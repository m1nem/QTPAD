#include "widgets/analogstickwidget.h"

#include <QFocusEvent>
#include <QMouseEvent>
#include <QPainter>
#include <QRadialGradient>

#include <cmath>

namespace
{
constexpr int kStickMax = 32767;
constexpr int kStickMin = -32768;
} // namespace

AnalogStickWidget::AnalogStickWidget(const QString &label, const QColor &accentColor, QWidget *parent)
    : QWidget(parent)
    , label_(label)
    , accentColor_(accentColor)
{
    setMouseTracking(true);
    setFocusPolicy(Qt::StrongFocus);
    setCursor(Qt::OpenHandCursor);

    returnTimer_.setInterval(16);
    connect(&returnTimer_, &QTimer::timeout, this, &AnalogStickWidget::onReturnAnimationTick);
}

void AnalogStickWidget::resetVisual()
{
    dragging_ = false;
    returnTimer_.stop();
    targetNormX_ = 0.0;
    targetNormY_ = 0.0;
    visualNormX_ = 0.0;
    visualNormY_ = 0.0;
    setCursor(hovered_ ? Qt::OpenHandCursor : Qt::ArrowCursor);
    update();
}

void AnalogStickWidget::paintEvent(QPaintEvent *event)
{
    Q_UNUSED(event);

    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing, true);

    const QPointF center = rect().center();
    const qreal outerRadius = static_cast<qreal>(qMin(width(), height())) * 0.45;
    if (outerRadius <= 4.0) {
        return;
    }

    const qreal travelRadius = outerRadius * 0.72;
    const QPointF knobCenter = center + QPointF(visualNormX_ * travelRadius, visualNormY_ * travelRadius);

    // Outer recessed bezel
    QRadialGradient baseGrad(center, outerRadius);
    baseGrad.setColorAt(0.0, QColor("#090e1a"));
    baseGrad.setColorAt(0.82, QColor("#111a2e"));
    baseGrad.setColorAt(1.0, QColor("#1e293b"));

    QColor ringColor = dragging_ ? accentColor_ : (hovered_ ? accentColor_.lighter(120) : QColor("#334155"));
    painter.setPen(QPen(ringColor, dragging_ ? 2.6 : 1.8));
    painter.setBrush(baseGrad);
    painter.drawEllipse(center, outerRadius, outerRadius);

    // Inner limit boundary circle
    painter.setPen(QPen(QColor(accentColor_.red(), accentColor_.green(), accentColor_.blue(), dragging_ ? 95 : 40), 1.2, Qt::DashLine));
    painter.setBrush(Qt::NoBrush);
    painter.drawEllipse(center, travelRadius, travelRadius);

    // Crosshair lines
    painter.setPen(QPen(QColor("#1e293b"), 1.0));
    painter.drawLine(QPointF(center.x() - travelRadius, center.y()), QPointF(center.x() + travelRadius, center.y()));
    painter.drawLine(QPointF(center.x(), center.y() - travelRadius), QPointF(center.x(), center.y() + travelRadius));

    // Deflection vector line
    if (std::hypot(visualNormX_, visualNormY_) > 0.02) {
        QColor beamColor = accentColor_;
        beamColor.setAlpha(170);
        painter.setPen(QPen(beamColor, 2.5, Qt::SolidLine, Qt::RoundCap));
        painter.drawLine(center, knobCenter);
    }

    // Thumbstick cap
    const qreal knobRadius = outerRadius * 0.34;
    QRadialGradient knobGrad(knobCenter - QPointF(knobRadius * 0.25, knobRadius * 0.25), knobRadius * 1.25);
    if (dragging_) {
        knobGrad.setColorAt(0.0, accentColor_.lighter(135));
        knobGrad.setColorAt(0.65, accentColor_);
        knobGrad.setColorAt(1.0, accentColor_.darker(160));
    } else {
        knobGrad.setColorAt(0.0, QColor("#334155"));
        knobGrad.setColorAt(0.7, QColor("#1e293b"));
        knobGrad.setColorAt(1.0, QColor("#0f172a"));
    }

    painter.setPen(QPen(dragging_ ? QColor("#f8fafc") : accentColor_, dragging_ ? 2.0 : 1.4));
    painter.setBrush(knobGrad);
    painter.drawEllipse(knobCenter, knobRadius, knobRadius);

    // Grip concave inner ring on cap
    painter.setPen(QPen(QColor(255, 255, 255, dragging_ ? 90 : 35), 1.0));
    painter.setBrush(Qt::NoBrush);
    painter.drawEllipse(knobCenter, knobRadius * 0.62, knobRadius * 0.62);

    // Stick label (L / R)
    QFont font = painter.font();
    font.setBold(true);
    font.setPointSizeF(qMax(8.0, knobRadius * 0.55));
    painter.setFont(font);
    painter.setPen(dragging_ ? QColor("#090e1a") : QColor("#e2e8f0"));
    painter.drawText(
        QRectF(knobCenter.x() - knobRadius, knobCenter.y() - knobRadius, knobRadius * 2.0, knobRadius * 2.0),
        Qt::AlignCenter,
        label_);
}

void AnalogStickWidget::mousePressEvent(QMouseEvent *event)
{
    if (event->button() != Qt::LeftButton) {
        QWidget::mousePressEvent(event);
        return;
    }

    returnTimer_.stop();
    dragging_ = true;
    setCursor(Qt::ClosedHandCursor);

    emit dragStarted();
    updateFromCursor(event->pos());
    event->accept();
}

void AnalogStickWidget::mouseMoveEvent(QMouseEvent *event)
{
    if (!dragging_) {
        QWidget::mouseMoveEvent(event);
        return;
    }

    updateFromCursor(event->pos());
    event->accept();
}

void AnalogStickWidget::mouseReleaseEvent(QMouseEvent *event)
{
    if (event->button() == Qt::LeftButton && dragging_) {
        finishDrag();
        event->accept();
        return;
    }
    QWidget::mouseReleaseEvent(event);
}

void AnalogStickWidget::focusOutEvent(QFocusEvent *event)
{
    if (dragging_) {
        finishDrag();
    }
    QWidget::focusOutEvent(event);
}

void AnalogStickWidget::enterEvent(QEvent *event)
{
    hovered_ = true;
    if (!dragging_) {
        setCursor(Qt::OpenHandCursor);
    }
    update();
    QWidget::enterEvent(event);
}

void AnalogStickWidget::leaveEvent(QEvent *event)
{
    hovered_ = false;
    if (!dragging_) {
        setCursor(Qt::ArrowCursor);
    }
    update();
    QWidget::leaveEvent(event);
}

void AnalogStickWidget::updateFromCursor(const QPoint &pos)
{
    const QPointF center = rect().center();
    const qreal outerRadius = static_cast<qreal>(qMin(width(), height())) * 0.45;
    const qreal travelRadius = outerRadius * 0.72;
    if (travelRadius <= 1.0) {
        return;
    }

    qreal nx = (static_cast<qreal>(pos.x()) - center.x()) / travelRadius;
    qreal ny = (static_cast<qreal>(pos.y()) - center.y()) / travelRadius;
    const qreal length = std::hypot(nx, ny);
    if (length > 1.0) {
        nx /= length;
        ny /= length;
    }

    targetNormX_ = nx;
    targetNormY_ = ny;
    visualNormX_ = nx;
    visualNormY_ = ny;

    const int rawX = (nx < 0.0)
        ? static_cast<int>(std::round(nx * static_cast<qreal>(-kStickMin)))
        : static_cast<int>(std::round(nx * static_cast<qreal>(kStickMax)));
    const int rawY = (ny < 0.0)
        ? static_cast<int>(std::round(ny * static_cast<qreal>(-kStickMin)))
        : static_cast<int>(std::round(ny * static_cast<qreal>(kStickMax)));

    emit stickMoved(qBound(kStickMin, rawX, kStickMax), qBound(kStickMin, rawY, kStickMax));
    update();
}

void AnalogStickWidget::finishDrag()
{
    dragging_ = false;
    targetNormX_ = 0.0;
    targetNormY_ = 0.0;
    setCursor(hovered_ ? Qt::OpenHandCursor : Qt::ArrowCursor);

    emit stickMoved(0, 0);
    emit dragEnded();

    if (std::hypot(visualNormX_, visualNormY_) > 0.01) {
        returnTimer_.start();
    } else {
        visualNormX_ = 0.0;
        visualNormY_ = 0.0;
    }
    update();
}

void AnalogStickWidget::onReturnAnimationTick()
{
    visualNormX_ *= 0.62;
    visualNormY_ *= 0.62;

    if (std::hypot(visualNormX_, visualNormY_) < 0.015) {
        visualNormX_ = 0.0;
        visualNormY_ = 0.0;
        returnTimer_.stop();
    }
    update();
}
