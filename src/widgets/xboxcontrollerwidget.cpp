#include "widgets/xboxcontrollerwidget.h"

#include "controllerstate.h"
#include "widgets/analogstickwidget.h"
#include "widgets/controllerbuttonwidget.h"
#include "widgets/dpadwidget.h"
#include "widgets/triggerwidget.h"

#include <QLinearGradient>
#include <QPainter>
#include <QPainterPath>

#include <linux/input-event-codes.h>

XboxControllerWidget::XboxControllerWidget(ControllerState &state, QWidget *parent)
    : QWidget(parent)
    , state_(state)
{
    setMinimumSize(680, 430);

    const QColor systemAccent(QStringLiteral("#38bdf8"));
    const QColor rightStickAccent(QStringLiteral("#a855f7"));

    leftStick_ = new AnalogStickWidget(QStringLiteral("L"), systemAccent, this);
    rightStick_ = new AnalogStickWidget(QStringLiteral("R"), rightStickAccent, this);
    dpad_ = new DPadWidget(systemAccent, this);

    ltTrigger_ = new TriggerWidget(ABS_Z, QStringLiteral("LT"), QColor("#f97316"), this);
    rtTrigger_ = new TriggerWidget(ABS_RZ, QStringLiteral("RT"), QColor("#f97316"), this);

    lbButton_ = new ControllerButtonWidget(BTN_TL, QStringLiteral("LB"), systemAccent, ControllerButtonWidget::Shape::Shoulder, this);
    rbButton_ = new ControllerButtonWidget(BTN_TR, QStringLiteral("RB"), systemAccent, ControllerButtonWidget::Shape::Shoulder, this);

    aButton_ = new ControllerButtonWidget(BTN_SOUTH, QStringLiteral("A"), QColor("#22c55e"), ControllerButtonWidget::Shape::Circle, this);
    bButton_ = new ControllerButtonWidget(BTN_EAST, QStringLiteral("B"), QColor("#ef4444"), ControllerButtonWidget::Shape::Circle, this);
    xButton_ = new ControllerButtonWidget(BTN_WEST, QStringLiteral("X"), QColor("#3b82f6"), ControllerButtonWidget::Shape::Circle, this);
    yButton_ = new ControllerButtonWidget(BTN_NORTH, QStringLiteral("Y"), QColor("#eab308"), ControllerButtonWidget::Shape::Circle, this);

    backButton_ = new ControllerButtonWidget(BTN_SELECT, QStringLiteral("BACK"), QColor("#94a3b8"), ControllerButtonWidget::Shape::Pill, this);
    startButton_ = new ControllerButtonWidget(BTN_START, QStringLiteral("START"), QColor("#94a3b8"), ControllerButtonWidget::Shape::Pill, this);
    guideButton_ = new ControllerButtonWidget(BTN_MODE, QStringLiteral("XBOX"), QColor("#10b981"), ControllerButtonWidget::Shape::Circle, this);

    lsClickButton_ = new ControllerButtonWidget(BTN_THUMBL, QStringLiteral("LS"), systemAccent, ControllerButtonWidget::Shape::Pill, this);
    rsClickButton_ = new ControllerButtonWidget(BTN_THUMBR, QStringLiteral("RS"), rightStickAccent, ControllerButtonWidget::Shape::Pill, this);

    const QList<ControllerButtonWidget *> allButtons = {
        lbButton_,
        rbButton_,
        aButton_,
        bButton_,
        xButton_,
        yButton_,
        backButton_,
        startButton_,
        guideButton_,
        lsClickButton_,
        rsClickButton_,
    };

    for (ControllerButtonWidget *btn : allButtons) {
        buttonMap_.insert(btn->buttonCode(), btn);
        connect(btn, &ControllerButtonWidget::manualStateChanged, &state_, &ControllerState::setManualButtonState);
    }

    // Left stick connections
    connect(leftStick_, &AnalogStickWidget::stickMoved, &state_, &ControllerState::setLeftStickPosition);
    connect(leftStick_, &AnalogStickWidget::dragEnded, &state_, &ControllerState::onLeftStickDragEnded);

    // Right stick connections (including automatic LB hold start/end)
    connect(rightStick_, &AnalogStickWidget::dragStarted, &state_, &ControllerState::onRightStickDragStarted);
    connect(rightStick_, &AnalogStickWidget::stickMoved, &state_, &ControllerState::setRightStickPosition);
    connect(rightStick_, &AnalogStickWidget::dragEnded, &state_, &ControllerState::onRightStickDragEnded);

    // Triggers
    connect(ltTrigger_, &TriggerWidget::triggerValueChanged, &state_, &ControllerState::setTriggerValue);
    connect(rtTrigger_, &TriggerWidget::triggerValueChanged, &state_, &ControllerState::setTriggerValue);

    // D-Pad
    connect(dpad_, &DPadWidget::directionsChanged, &state_, &ControllerState::setDPadDirections);

    // State -> GUI visual synchronization
    connect(&state_, &ControllerState::buttonStateChanged, this, [this](int buttonCode, bool active) {
        if (ControllerButtonWidget *btn = buttonMap_.value(buttonCode, nullptr)) {
            btn->setVisualActive(active);
        }
    });

    connect(&state_, &ControllerState::triggerValueChanged, this, [this](int axisCode, int value) {
        if (axisCode == ABS_Z) {
            ltTrigger_->setVisualValue(value);
        } else if (axisCode == ABS_RZ) {
            rtTrigger_->setVisualValue(value);
        }
    });

    connect(&state_, &ControllerState::dpadStateChanged, this, [this](bool up, bool down, bool left, bool right) {
        dpad_->setVisualDirections(up, down, left, right);
    });

    connect(&state_, &ControllerState::leftStickChanged, this, [this](int x, int y) {
        if (x == 0 && y == 0) {
            leftStick_->resetVisual();
        }
    });

    connect(&state_, &ControllerState::rightStickChanged, this, [this](int x, int y) {
        if (x == 0 && y == 0) {
            rightStick_->resetVisual();
        }
    });

    syncAllFromState();
    layoutControls();
}

void XboxControllerWidget::setControlsEnabled(bool enabled)
{
    const QList<QWidget *> children = {
        leftStick_,
        rightStick_,
        dpad_,
        ltTrigger_,
        rtTrigger_,
        lbButton_,
        rbButton_,
        aButton_,
        bButton_,
        xButton_,
        yButton_,
        backButton_,
        startButton_,
        guideButton_,
        lsClickButton_,
        rsClickButton_,
    };

    for (QWidget *w : children) {
        if (w != nullptr) {
            w->setEnabled(enabled);
        }
    }
}

QRectF XboxControllerWidget::computeControllerBounds() const
{
    const qreal availW = static_cast<qreal>(width()) - 24.0;
    const qreal availH = static_cast<qreal>(height()) - 16.0;
    if (availW <= 10.0 || availH <= 10.0) {
        return QRectF(0.0, 0.0, width(), height());
    }

    constexpr qreal targetAspect = 1.56;
    qreal boxW = availW;
    qreal boxH = boxW / targetAspect;
    if (boxH > availH) {
        boxH = availH;
        boxW = boxH * targetAspect;
    }

    const qreal x = (static_cast<qreal>(width()) - boxW) * 0.5;
    const qreal y = (static_cast<qreal>(height()) - boxH) * 0.5;
    return QRectF(x, y, boxW, boxH);
}

void XboxControllerWidget::paintEvent(QPaintEvent *event)
{
    Q_UNUSED(event);

    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing, true);

    const QRectF b = computeControllerBounds();
    const qreal x = b.x();
    const qreal y = b.y();
    const qreal w = b.width();
    const qreal h = b.height();

    // Sculpted Xbox 360 gamepad shell path (body starts below shoulder triggers/bumpers)
    const qreal topY = y + h * 0.17;
    QPainterPath shell;
    shell.moveTo(x + w * 0.24, topY);
    shell.cubicTo(x + w * 0.38, topY - h * 0.03, x + w * 0.62, topY - h * 0.03, x + w * 0.76, topY);
    // Right shoulder into right grip
    shell.cubicTo(x + w * 0.89, topY + h * 0.03, x + w * 0.96, y + h * 0.34, x + w * 0.96, y + h * 0.62);
    shell.cubicTo(x + w * 0.96, y + h * 0.84, x + w * 0.89, y + h * 0.97, x + w * 0.80, y + h * 0.96);
    shell.cubicTo(x + w * 0.72, y + h * 0.95, x + w * 0.67, y + h * 0.80, x + w * 0.62, y + h * 0.74);
    // Bottom center arch
    shell.cubicTo(x + w * 0.55, y + h * 0.71, x + w * 0.45, y + h * 0.71, x + w * 0.38, y + h * 0.74);
    // Left grip up to left shoulder
    shell.cubicTo(x + w * 0.33, y + h * 0.80, x + w * 0.28, y + h * 0.95, x + w * 0.20, y + h * 0.96);
    shell.cubicTo(x + w * 0.11, y + h * 0.97, x + w * 0.04, y + h * 0.84, x + w * 0.04, y + h * 0.62);
    shell.cubicTo(x + w * 0.04, y + h * 0.34, x + w * 0.11, topY + h * 0.03, x + w * 0.24, topY);
    shell.closeSubpath();

    // Soft drop shadow
    painter.save();
    painter.translate(0.0, 6.0);
    painter.setPen(Qt::NoPen);
    painter.setBrush(QColor(2, 6, 23, 150));
    painter.drawPath(shell);
    painter.restore();

    // Main metallic dark-slate body fill
    QLinearGradient shellGrad(x, topY, x, y + h);
    shellGrad.setColorAt(0.0, QColor("#1e293b"));
    shellGrad.setColorAt(0.45, QColor("#131c2e"));
    shellGrad.setColorAt(1.0, QColor("#0b1120"));

    painter.setPen(QPen(QColor("#334155"), 2.2));
    painter.setBrush(shellGrad);
    painter.drawPath(shell);

    // Subtle inner rim highlight
    painter.setPen(QPen(QColor(148, 163, 184, 40), 1.0));
    painter.setBrush(Qt::NoBrush);
    painter.drawPath(shell);

    // Decorative grip seam lines
    painter.setPen(QPen(QColor("#0f172a"), 1.6));
    painter.drawLine(QPointF(x + w * 0.17, y + h * 0.56), QPointF(x + w * 0.14, y + h * 0.89));
    painter.drawLine(QPointF(x + w * 0.83, y + h * 0.56), QPointF(x + w * 0.86, y + h * 0.89));

    // ABXY circular island backdrop
    const QPointF abxyCenter(x + w * 0.775, y + h * 0.385);
    const qreal abxyIslandRadius = h * 0.165;
    painter.setPen(QPen(QColor("#263348"), 1.4));
    painter.setBrush(QColor("#0d1526"));
    painter.drawEllipse(abxyCenter, abxyIslandRadius, abxyIslandRadius);
}

void XboxControllerWidget::resizeEvent(QResizeEvent *event)
{
    QWidget::resizeEvent(event);
    layoutControls();
}

void XboxControllerWidget::layoutControls()
{
    const QRectF b = computeControllerBounds();
    const qreal x = b.x();
    const qreal y = b.y();
    const qreal w = b.width();
    const qreal h = b.height();

    const auto placeCentered = [](QWidget *widget, qreal cx, qreal cy, qreal widthPx, qreal heightPx) {
        if (widget == nullptr) {
            return;
        }
        widget->setGeometry(
            static_cast<int>(cx - widthPx * 0.5),
            static_cast<int>(cy - heightPx * 0.5),
            static_cast<int>(widthPx),
            static_cast<int>(heightPx));
    };

    // Analog triggers (LT / RT) at top shoulders
    const qreal trigW = w * 0.125;
    const qreal trigH = h * 0.072;
    placeCentered(ltTrigger_, x + w * 0.225, y + h * 0.042, trigW, trigH);
    placeCentered(rtTrigger_, x + w * 0.775, y + h * 0.042, trigW, trigH);

    // Shoulder bumpers (LB / RB) directly below triggers
    const qreal bumperW = w * 0.165;
    const qreal bumperH = h * 0.075;
    placeCentered(lbButton_, x + w * 0.225, y + h * 0.125, bumperW, bumperH);
    placeCentered(rbButton_, x + w * 0.775, y + h * 0.125, bumperW, bumperH);

    // Asymmetric Xbox 360 Left Stick (upper-left) + LS click pill
    const qreal stickSize = h * 0.295;
    placeCentered(leftStick_, x + w * 0.225, y + h * 0.375, stickSize, stickSize);
    placeCentered(lsClickButton_, x + w * 0.225, y + h * 0.558, w * 0.068, h * 0.052);

    // D-Pad (lower-left)
    const qreal dpadSize = h * 0.245;
    placeCentered(dpad_, x + w * 0.365, y + h * 0.575, dpadSize, dpadSize);

    // Asymmetric Xbox 360 Right Stick (lower-right) + RS click pill
    placeCentered(rightStick_, x + w * 0.635, y + h * 0.575, stickSize, stickSize);
    placeCentered(rsClickButton_, x + w * 0.635, y + h * 0.758, w * 0.068, h * 0.052);

    // Center cluster: Back, Xbox Guide, Start
    const qreal guideSize = h * 0.112;
    const qreal menuW = w * 0.076;
    const qreal menuH = h * 0.056;
    placeCentered(backButton_, x + w * 0.402, y + h * 0.365, menuW, menuH);
    placeCentered(guideButton_, x + w * 0.500, y + h * 0.355, guideSize, guideSize);
    placeCentered(startButton_, x + w * 0.598, y + h * 0.365, menuW, menuH);

    // Face buttons (A, B, X, Y) diamond on upper-right
    const qreal abxyCenterX = x + w * 0.775;
    const qreal abxyCenterY = y + h * 0.385;
    const qreal faceOffset = h * 0.095;
    const qreal faceBtnSize = h * 0.094;

    placeCentered(yButton_, abxyCenterX, abxyCenterY - faceOffset, faceBtnSize, faceBtnSize);
    placeCentered(aButton_, abxyCenterX, abxyCenterY + faceOffset, faceBtnSize, faceBtnSize);
    placeCentered(xButton_, abxyCenterX - faceOffset, abxyCenterY, faceBtnSize, faceBtnSize);
    placeCentered(bButton_, abxyCenterX + faceOffset, abxyCenterY, faceBtnSize, faceBtnSize);
}

void XboxControllerWidget::syncAllFromState()
{
    for (auto it = buttonMap_.cbegin(); it != buttonMap_.cend(); ++it) {
        it.value()->setVisualActive(state_.isButtonActive(it.key()));
    }
    ltTrigger_->setVisualValue(state_.triggerValue(ABS_Z));
    rtTrigger_->setVisualValue(state_.triggerValue(ABS_RZ));
    dpad_->setVisualDirections(state_.dpadUp(), state_.dpadDown(), state_.dpadLeft(), state_.dpadRight());
}
