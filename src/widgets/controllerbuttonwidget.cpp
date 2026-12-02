#include "widgets/controllerbuttonwidget.h"

#include <QFocusEvent>
#include <QMouseEvent>
#include <QPainter>
#include <QPainterPath>

ControllerButtonWidget::ControllerButtonWidget(
    int buttonCode,
    const QString &label,
    const QColor &accentColor,
    Shape shape,
    QWidget *parent)
    : QWidget(parent)
    , buttonCode_(buttonCode)
    , label_(label)
    , accentColor_(accentColor)
    , shape_(shape)
{
    setCursor(Qt::PointingHandCursor);
    setFocusPolicy(Qt::StrongFocus);
    setToolTip(QStringLiteral("%1 — LPM: wciśnij | PPM: zablokuj przytrzymanie").arg(label_));
}

int ControllerButtonWidget::buttonCode() const
{
    return buttonCode_;
}

void ControllerButtonWidget::setVisualActive(bool active)
{
    if (visualActive_ == active) {
        return;
    }
    visualActive_ = active;
    update();
}

void ControllerButtonWidget::resetInteraction()
{
    const bool hadState = lmbPressed_ || holdLocked_ || visualActive_;
    lmbPressed_ = false;
    holdLocked_ = false;
    visualActive_ = false;
    if (hadState) {
        update();
    }
}

void ControllerButtonWidget::paintEvent(QPaintEvent *event)
{
    Q_UNUSED(event);

    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing, true);

    const QRectF bounds = QRectF(rect()).adjusted(2.0, 2.0, -2.0, -2.0);
    if (bounds.width() <= 2.0 || bounds.height() <= 2.0) {
        return;
    }

    const bool active = visualActive_ || lmbPressed_ || holdLocked_;

    QColor fillColor = active
        ? accentColor_
        : (hovered_ ? QColor("#253349") : QColor("#182234"));
    QColor borderColor = active
        ? QColor("#f8fafc")
        : (hovered_ ? accentColor_ : accentColor_.darker(135));

    painter.setPen(QPen(borderColor, active ? 2.2 : 1.6));
    painter.setBrush(fillColor);

    if (shape_ == Shape::Circle) {
        const qreal diameter = qMin(bounds.width(), bounds.height());
        const QRectF circleRect(
            bounds.center().x() - diameter * 0.5,
            bounds.center().y() - diameter * 0.5,
            diameter,
            diameter);
        painter.drawEllipse(circleRect);

        // Glossy inner highlight
        painter.setPen(QPen(QColor(255, 255, 255, active ? 110 : 35), 1.0));
        painter.setBrush(Qt::NoBrush);
        painter.drawEllipse(circleRect.adjusted(2.5, 2.5, -2.5, -2.5));
    } else if (shape_ == Shape::Pill) {
        const qreal radius = bounds.height() * 0.5;
        painter.drawRoundedRect(bounds, radius, radius);
    } else {
        // Contoured shoulder bumper (LB / RB)
        QPainterPath path;
        const qreal r = qMin(bounds.height() * 0.42, 14.0);
        path.addRoundedRect(bounds, r, r);
        painter.drawPath(path);
    }

    QFont font = painter.font();
    font.setBold(true);
    const qreal baseFontPt = (shape_ == Shape::Circle)
        ? qMax(9.0, qMin(bounds.width(), bounds.height()) * 0.36)
        : qMax(8.5, bounds.height() * 0.36);
    font.setPointSizeF(baseFontPt);
    painter.setFont(font);

    painter.setPen(active ? QColor("#090e1a") : QColor("#f1f5f9"));
    painter.drawText(bounds, Qt::AlignCenter, label_);

    if (holdLocked_) {
        QFont badgeFont = font;
        badgeFont.setPointSizeF(6.5);
        painter.setFont(badgeFont);
        painter.setPen(QColor("#090e1a"));
        painter.drawText(bounds.adjusted(0.0, 0.0, -4.0, -1.0), Qt::AlignRight | Qt::AlignBottom, QStringLiteral("H"));
    }
}

void ControllerButtonWidget::mousePressEvent(QMouseEvent *event)
{
    if (event->button() == Qt::LeftButton) {
        lmbPressed_ = true;
        emitCombinedState();
        update();
        event->accept();
        return;
    }

    if (event->button() == Qt::RightButton) {
        holdLocked_ = !holdLocked_;
        emitCombinedState();
        update();
        event->accept();
        return;
    }

    QWidget::mousePressEvent(event);
}

void ControllerButtonWidget::mouseReleaseEvent(QMouseEvent *event)
{
    if (event->button() == Qt::LeftButton && lmbPressed_) {
        lmbPressed_ = false;
        holdLocked_ = false;
        emitCombinedState();
        update();
        event->accept();
        return;
    }

    QWidget::mouseReleaseEvent(event);
}

void ControllerButtonWidget::focusOutEvent(QFocusEvent *event)
{
    if (lmbPressed_) {
        lmbPressed_ = false;
        emitCombinedState();
        update();
    }
    QWidget::focusOutEvent(event);
}

void ControllerButtonWidget::enterEvent(QEvent *event)
{
    hovered_ = true;
    update();
    QWidget::enterEvent(event);
}

void ControllerButtonWidget::leaveEvent(QEvent *event)
{
    hovered_ = false;
    update();
    QWidget::leaveEvent(event);
}

void ControllerButtonWidget::emitCombinedState()
{
    emit manualStateChanged(buttonCode_, lmbPressed_ || holdLocked_);
}
