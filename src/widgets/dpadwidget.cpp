#include "widgets/dpadwidget.h"

#include <QFocusEvent>
#include <QMouseEvent>
#include <QPainter>
#include <QPainterPath>

#include <cmath>

DPadWidget::DPadWidget(const QColor &accentColor, QWidget *parent)
    : QWidget(parent)
    , accentColor_(accentColor)
{
    setCursor(Qt::PointingHandCursor);
    setFocusPolicy(Qt::StrongFocus);
    setToolTip(QStringLiteral("D-Pad — LPM: kierunki i skosy (np. góra+prawo) | PPM: zablokuj kierunek"));
}

void DPadWidget::setVisualDirections(bool up, bool down, bool left, bool right)
{
    if (visUp_ == up && visDown_ == down && visLeft_ == left && visRight_ == right) {
        return;
    }
    visUp_ = up;
    visDown_ = down;
    visLeft_ = left;
    visRight_ = right;
    update();
}

void DPadWidget::resetInteraction()
{
    draggingLmb_ = false;
    lmbUp_ = false;
    lmbDown_ = false;
    lmbLeft_ = false;
    lmbRight_ = false;
    lockUp_ = false;
    lockDown_ = false;
    lockLeft_ = false;
    lockRight_ = false;
    visUp_ = false;
    visDown_ = false;
    visLeft_ = false;
    visRight_ = false;
    update();
}

void DPadWidget::paintEvent(QPaintEvent *event)
{
    Q_UNUSED(event);

    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing, true);

    const QPointF center = rect().center();
    const qreal dishRadius = static_cast<qreal>(qMin(width(), height())) * 0.46;
    if (dishRadius <= 6.0) {
        return;
    }

    // Xbox 360 circular D-pad dish
    painter.setPen(QPen(hovered_ ? QColor("#475569") : QColor("#334155"), 1.8));
    painter.setBrush(QColor("#0b1220"));
    painter.drawEllipse(center, dishRadius, dishRadius);

    // Subtle diagonal indicator ticks
    const qreal diagInner = dishRadius * 0.56;
    const qreal diagOuter = dishRadius * 0.84;
    const qreal invSqrt2 = 0.70710678;

    const auto drawDiagDot = [&](qreal sx, qreal sy, bool active) {
        const QPointF p(center.x() + sx * invSqrt2 * (diagInner + diagOuter) * 0.5,
                        center.y() + sy * invSqrt2 * (diagInner + diagOuter) * 0.5);
        painter.setPen(Qt::NoPen);
        painter.setBrush(active ? accentColor_ : QColor("#1e293b"));
        painter.drawEllipse(p, dishRadius * 0.085, dishRadius * 0.085);
    };

    drawDiagDot(1.0, -1.0, visUp_ && visRight_);
    drawDiagDot(-1.0, -1.0, visUp_ && visLeft_);
    drawDiagDot(1.0, 1.0, visDown_ && visRight_);
    drawDiagDot(-1.0, 1.0, visDown_ && visLeft_);

    // Cross arms
    const qreal armWidth = dishRadius * 0.56;
    const qreal armLength = dishRadius * 0.86;
    const qreal halfArm = armWidth * 0.5;

    const QRectF upRect(center.x() - halfArm, center.y() - armLength, armWidth, armLength - halfArm * 0.5);
    const QRectF downRect(center.x() - halfArm, center.y() + halfArm * 0.5, armWidth, armLength - halfArm * 0.5);
    const QRectF leftRect(center.x() - armLength, center.y() - halfArm, armLength - halfArm * 0.5, armWidth);
    const QRectF rightRect(center.x() + halfArm * 0.5, center.y() - halfArm, armLength - halfArm * 0.5, armWidth);
    const QRectF centerHub(center.x() - halfArm, center.y() - halfArm, armWidth, armWidth);

    const auto drawArm = [&](const QRectF &r, bool active, const QString &arrow) {
        painter.setPen(QPen(active ? QColor("#f8fafc") : QColor("#334155"), 1.4));
        painter.setBrush(active ? accentColor_ : QColor("#1e293b"));
        painter.drawRoundedRect(r, 5.0, 5.0);

        QFont font = painter.font();
        font.setBold(true);
        font.setPointSizeF(qMax(7.5, armWidth * 0.34));
        painter.setFont(font);
        painter.setPen(active ? QColor("#090e1a") : QColor("#94a3b8"));
        painter.drawText(r, Qt::AlignCenter, arrow);
    };

    drawArm(upRect, visUp_, QStringLiteral("▲"));
    drawArm(downRect, visDown_, QStringLiteral("▼"));
    drawArm(leftRect, visLeft_, QStringLiteral("◀"));
    drawArm(rightRect, visRight_, QStringLiteral("▶"));

    // Center pivot
    painter.setPen(Qt::NoPen);
    painter.setBrush(QColor("#172033"));
    painter.drawEllipse(centerHub.adjusted(3.0, 3.0, -3.0, -3.0));
}

void DPadWidget::mousePressEvent(QMouseEvent *event)
{
    if (event->button() == Qt::LeftButton) {
        draggingLmb_ = true;
        detectDirectionsAt(event->pos(), lmbUp_, lmbDown_, lmbLeft_, lmbRight_);
        emitCombinedDirections();
        event->accept();
        return;
    }

    if (event->button() == Qt::RightButton) {
        bool u = false;
        bool d = false;
        bool l = false;
        bool r = false;
        detectDirectionsAt(event->pos(), u, d, l, r);
        if (u) {
            lockUp_ = !lockUp_;
        }
        if (d) {
            lockDown_ = !lockDown_;
        }
        if (l) {
            lockLeft_ = !lockLeft_;
        }
        if (r) {
            lockRight_ = !lockRight_;
        }
        emitCombinedDirections();
        event->accept();
        return;
    }

    QWidget::mousePressEvent(event);
}

void DPadWidget::mouseMoveEvent(QMouseEvent *event)
{
    if (draggingLmb_) {
        detectDirectionsAt(event->pos(), lmbUp_, lmbDown_, lmbLeft_, lmbRight_);
        emitCombinedDirections();
        event->accept();
        return;
    }

    QWidget::mouseMoveEvent(event);
}

void DPadWidget::mouseReleaseEvent(QMouseEvent *event)
{
    if (event->button() == Qt::LeftButton && draggingLmb_) {
        draggingLmb_ = false;
        lmbUp_ = false;
        lmbDown_ = false;
        lmbLeft_ = false;
        lmbRight_ = false;
        emitCombinedDirections();
        event->accept();
        return;
    }

    QWidget::mouseReleaseEvent(event);
}

void DPadWidget::focusOutEvent(QFocusEvent *event)
{
    if (draggingLmb_) {
        draggingLmb_ = false;
        lmbUp_ = false;
        lmbDown_ = false;
        lmbLeft_ = false;
        lmbRight_ = false;
        emitCombinedDirections();
    }
    QWidget::focusOutEvent(event);
}

void DPadWidget::enterEvent(QEvent *event)
{
    hovered_ = true;
    update();
    QWidget::enterEvent(event);
}

void DPadWidget::leaveEvent(QEvent *event)
{
    hovered_ = false;
    update();
    QWidget::leaveEvent(event);
}

void DPadWidget::detectDirectionsAt(const QPoint &pos, bool &up, bool &down, bool &left, bool &right) const
{
    const QPointF center = rect().center();
    const qreal dishRadius = static_cast<qreal>(qMin(width(), height())) * 0.46;
    if (dishRadius <= 2.0) {
        up = down = left = right = false;
        return;
    }

    const qreal nx = (static_cast<qreal>(pos.x()) - center.x()) / dishRadius;
    const qreal ny = (static_cast<qreal>(pos.y()) - center.y()) / dishRadius;
    const qreal dist = std::hypot(nx, ny);

    if (dist < 0.16) {
        up = down = left = right = false;
        return;
    }

    const qreal invDist = 1.0 / dist;
    const qreal dirX = nx * invDist;
    const qreal dirY = ny * invDist;

    // 0.34 threshold naturally activates both axes on diagonals (cos 45° ≈ 0.707 > 0.34)
    up = (dirY < -0.34);
    down = (dirY > 0.34);
    left = (dirX < -0.34);
    right = (dirX > 0.34);
}

void DPadWidget::emitCombinedDirections()
{
    const bool u = lmbUp_ || lockUp_;
    const bool d = lmbDown_ || lockDown_;
    const bool l = lmbLeft_ || lockLeft_;
    const bool r = lmbRight_ || lockRight_;

    setVisualDirections(u, d, l, r);
    emit directionsChanged(u, d, l, r);
}
