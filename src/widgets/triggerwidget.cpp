#include "widgets/triggerwidget.h"

#include <QFocusEvent>
#include <QMouseEvent>
#include <QPainter>

#include <algorithm>
#include <cmath>

TriggerWidget::TriggerWidget(int axisCode, const QString &label, const QColor &accentColor, QWidget *parent)
    : QWidget(parent)
    , axisCode_(axisCode)
    , label_(label)
    , accentColor_(accentColor)
{
    setCursor(Qt::PointingHandCursor);
    setFocusPolicy(Qt::StrongFocus);
    setToolTip(QStringLiteral("%1 (0–255) — LPM: przeciągnij analogowo | PPM: zablokuj poziom").arg(label_));
}

int TriggerWidget::axisCode() const
{
    return axisCode_;
}

void TriggerWidget::setVisualValue(int value)
{
    const int clamped = std::clamp(value, 0, 255);
    if (value_ == clamped) {
        return;
    }
    value_ = clamped;
    update();
}

void TriggerWidget::resetInteraction()
{
    draggingLmb_ = false;
    draggingRmb_ = false;
    holdLocked_ = false;
    value_ = 0;
    update();
}

void TriggerWidget::paintEvent(QPaintEvent *event)
{
    Q_UNUSED(event);

    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing, true);

    const QRectF bounds = QRectF(rect()).adjusted(2.0, 2.0, -2.0, -2.0);
    if (bounds.width() <= 4.0 || bounds.height() <= 4.0) {
        return;
    }

    const qreal ratio = static_cast<qreal>(value_) / 255.0;
    const bool active = value_ > 0;

    painter.setPen(QPen(active ? accentColor_ : (hovered_ ? accentColor_.darker(115) : QColor("#334155")), active ? 2.0 : 1.5));
    painter.setBrush(QColor("#11192a"));
    painter.drawRoundedRect(bounds, 9.0, 9.0);

    // Analog fill gauge from top to bottom (simulating trigger pull)
    if (ratio > 0.0) {
        QRectF fillRect = bounds.adjusted(2.0, 2.0, -2.0, -2.0);
        fillRect.setHeight(fillRect.height() * ratio);

        QColor fillColor = accentColor_;
        fillColor.setAlpha(215);
        painter.setPen(Qt::NoPen);
        painter.setBrush(fillColor);
        painter.drawRoundedRect(fillRect, 7.0, 7.0);
    }

    QFont font = painter.font();
    font.setBold(true);
    font.setPointSizeF(8.5);
    painter.setFont(font);
    painter.setPen(ratio > 0.55 ? QColor("#090e1a") : QColor("#f1f5f9"));

    const QString text = holdLocked_
        ? QStringLiteral("%1 %2 [H]").arg(label_).arg(value_)
        : QStringLiteral("%1 %2").arg(label_).arg(value_);
    painter.drawText(bounds, Qt::AlignCenter, text);
}

void TriggerWidget::mousePressEvent(QMouseEvent *event)
{
    if (event->button() == Qt::LeftButton) {
        draggingLmb_ = true;
        holdLocked_ = false;
        const int nextVal = valueFromPos(event->pos());
        setVisualValue(nextVal);
        emit triggerValueChanged(axisCode_, nextVal);
        event->accept();
        return;
    }

    if (event->button() == Qt::RightButton) {
        if (holdLocked_) {
            holdLocked_ = false;
            setVisualValue(0);
            emit triggerValueChanged(axisCode_, 0);
        } else {
            draggingRmb_ = true;
            holdLocked_ = true;
            const int nextVal = valueFromPos(event->pos());
            setVisualValue(nextVal);
            emit triggerValueChanged(axisCode_, nextVal);
        }
        event->accept();
        return;
    }

    QWidget::mousePressEvent(event);
}

void TriggerWidget::mouseMoveEvent(QMouseEvent *event)
{
    if (draggingLmb_ || draggingRmb_) {
        const int nextVal = valueFromPos(event->pos());
        setVisualValue(nextVal);
        emit triggerValueChanged(axisCode_, nextVal);
        event->accept();
        return;
    }

    QWidget::mouseMoveEvent(event);
}

void TriggerWidget::mouseReleaseEvent(QMouseEvent *event)
{
    if (event->button() == Qt::LeftButton && draggingLmb_) {
        draggingLmb_ = false;
        if (!holdLocked_) {
            setVisualValue(0);
            emit triggerValueChanged(axisCode_, 0);
        }
        event->accept();
        return;
    }

    if (event->button() == Qt::RightButton && draggingRmb_) {
        draggingRmb_ = false;
        event->accept();
        return;
    }

    QWidget::mouseReleaseEvent(event);
}

void TriggerWidget::focusOutEvent(QFocusEvent *event)
{
    if (draggingLmb_) {
        draggingLmb_ = false;
        if (!holdLocked_) {
            setVisualValue(0);
            emit triggerValueChanged(axisCode_, 0);
        }
    }
    draggingRmb_ = false;
    QWidget::focusOutEvent(event);
}

void TriggerWidget::enterEvent(QEvent *event)
{
    hovered_ = true;
    update();
    QWidget::enterEvent(event);
}

void TriggerWidget::leaveEvent(QEvent *event)
{
    hovered_ = false;
    update();
    QWidget::leaveEvent(event);
}

int TriggerWidget::valueFromPos(const QPoint &pos) const
{
    const qreal h = static_cast<qreal>(height());
    if (h <= 4.0) {
        return 255;
    }

    // Top edge = light pull (minimum 32 on click), bottom edge = full 255 pull
    const qreal norm = std::clamp(static_cast<qreal>(pos.y()) / h, 0.0, 1.0);
    const int scaled = static_cast<int>(std::round(32.0 + norm * 223.0));
    return std::clamp(scaled, 0, 255);
}
