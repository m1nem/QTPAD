#include "controllerstate.h"

#include "virtualxboxcontroller.h"

#include <QSettings>

#include <linux/input-event-codes.h>

#include <algorithm>
#include <array>

namespace
{
constexpr const char kSettingsOrg[] = "QtPad";
constexpr const char kSettingsApp[] = "Xbox360VirtualController";
constexpr const char kRightStickModeKey[] = "rightStick/mode";
constexpr const char kNoFocusOverlayKey[] = "window/noFocusOverlay";

constexpr std::array<int, 11> kAllButtons = {
    BTN_SOUTH,
    BTN_EAST,
    BTN_WEST,
    BTN_NORTH,
    BTN_TL,
    BTN_TR,
    BTN_SELECT,
    BTN_START,
    BTN_THUMBL,
    BTN_THUMBR,
    BTN_MODE,
};
} // namespace

ControllerState::ControllerState(VirtualXboxController &controller, QObject *parent)
    : QObject(parent)
    , controller_(controller)
{
    for (int code : kAllButtons) {
        manualButtons_.insert(code, false);
        effectiveButtons_.insert(code, false);
    }
    loadSettings();
}

ControllerState::RightStickMode ControllerState::rightStickMode() const
{
    return rightStickMode_;
}

void ControllerState::setRightStickMode(RightStickMode mode)
{
    if (rightStickMode_ == mode) {
        return;
    }

    rightStickMode_ = mode;
    saveSettings();

    rightStickAutoLbActive_ = (rightStickDragging_ && rightStickMode_ == RightStickMode::HoldLbWhileDragging);
    reconcileButtonState(BTN_TL);

    emit rightStickModeChanged(rightStickMode_);
}

bool ControllerState::noFocusOverlay() const
{
    return noFocusOverlay_;
}

void ControllerState::setNoFocusOverlay(bool enabled)
{
    if (noFocusOverlay_ == enabled) {
        return;
    }

    noFocusOverlay_ = enabled;
    saveSettings();
    emit noFocusOverlayChanged(noFocusOverlay_);
}

bool ControllerState::isButtonActive(int buttonCode) const
{
    return effectiveButtons_.value(buttonCode, false);
}

int ControllerState::triggerValue(int axisCode) const
{
    if (axisCode == ABS_Z) {
        return ltValue_;
    }
    if (axisCode == ABS_RZ) {
        return rtValue_;
    }
    return 0;
}

int ControllerState::leftStickX() const
{
    return leftStickX_;
}

int ControllerState::leftStickY() const
{
    return leftStickY_;
}

int ControllerState::rightStickX() const
{
    return rightStickX_;
}

int ControllerState::rightStickY() const
{
    return rightStickY_;
}

bool ControllerState::dpadUp() const
{
    return dpadUp_;
}

bool ControllerState::dpadDown() const
{
    return dpadDown_;
}

bool ControllerState::dpadLeft() const
{
    return dpadLeft_;
}

bool ControllerState::dpadRight() const
{
    return dpadRight_;
}

void ControllerState::setManualButtonState(int buttonCode, bool pressed)
{
    if (manualButtons_.value(buttonCode, false) == pressed) {
        return;
    }

    manualButtons_[buttonCode] = pressed;
    reconcileButtonState(buttonCode);
}

void ControllerState::setTriggerValue(int axisCode, int value)
{
    const int clamped = std::clamp(value, 0, 255);
    int *target = nullptr;
    if (axisCode == ABS_Z) {
        target = &ltValue_;
    } else if (axisCode == ABS_RZ) {
        target = &rtValue_;
    } else {
        return;
    }

    if (*target == clamped) {
        return;
    }

    *target = clamped;
    if (controller_.isReady() && !controller_.setTrigger(axisCode, clamped)) {
        emit backendError(controller_.errorString());
    }
    emit triggerValueChanged(axisCode, clamped);
}

void ControllerState::setDPadDirections(bool up, bool down, bool left, bool right)
{
    const bool dirChanged = (dpadUp_ != up || dpadDown_ != down || dpadLeft_ != left || dpadRight_ != right);
    dpadUp_ = up;
    dpadDown_ = down;
    dpadLeft_ = left;
    dpadRight_ = right;

    const int nextHatX = (right ? 1 : 0) - (left ? 1 : 0);
    const int nextHatY = (down ? 1 : 0) - (up ? 1 : 0);

    if (hatX_ != nextHatX || hatY_ != nextHatY) {
        hatX_ = nextHatX;
        hatY_ = nextHatY;
        if (controller_.isReady() && !controller_.setDPad(hatX_, hatY_)) {
            emit backendError(controller_.errorString());
        }
    }

    if (dirChanged) {
        emit dpadStateChanged(dpadUp_, dpadDown_, dpadLeft_, dpadRight_);
    }
}

void ControllerState::setLeftStickPosition(int x, int y)
{
    const int clampedX = std::clamp(x, -32768, 32767);
    const int clampedY = std::clamp(y, -32768, 32767);

    if (leftStickX_ == clampedX && leftStickY_ == clampedY) {
        return;
    }

    leftStickX_ = clampedX;
    leftStickY_ = clampedY;

    if (controller_.isReady() && !controller_.setLeftStick(leftStickX_, leftStickY_)) {
        emit backendError(controller_.errorString());
    }
    emit leftStickChanged(leftStickX_, leftStickY_);
}

void ControllerState::onLeftStickDragEnded()
{
    setLeftStickPosition(0, 0);
}

void ControllerState::onRightStickDragStarted()
{
    if (rightStickDragging_) {
        return;
    }

    rightStickDragging_ = true;
    if (rightStickMode_ == RightStickMode::HoldLbWhileDragging) {
        rightStickAutoLbActive_ = true;
        reconcileButtonState(BTN_TL);
    }
}

void ControllerState::setRightStickPosition(int x, int y)
{
    const int clampedX = std::clamp(x, -32768, 32767);
    const int clampedY = std::clamp(y, -32768, 32767);

    if (rightStickX_ == clampedX && rightStickY_ == clampedY) {
        return;
    }

    rightStickX_ = clampedX;
    rightStickY_ = clampedY;

    if (controller_.isReady() && !controller_.setRightStick(rightStickX_, rightStickY_)) {
        emit backendError(controller_.errorString());
    }
    emit rightStickChanged(rightStickX_, rightStickY_);
}

void ControllerState::onRightStickDragEnded()
{
    setRightStickPosition(0, 0);

    rightStickDragging_ = false;
    if (rightStickAutoLbActive_) {
        rightStickAutoLbActive_ = false;
        reconcileButtonState(BTN_TL);
    }
}

void ControllerState::releaseAll()
{
    rightStickDragging_ = false;
    rightStickAutoLbActive_ = false;

    for (int code : kAllButtons) {
        manualButtons_[code] = false;
        const bool wasActive = effectiveButtons_.value(code, false);
        effectiveButtons_[code] = false;
        if (wasActive) {
            emit buttonStateChanged(code, false);
        }
    }

    if (ltValue_ != 0) {
        ltValue_ = 0;
        emit triggerValueChanged(ABS_Z, 0);
    }
    if (rtValue_ != 0) {
        rtValue_ = 0;
        emit triggerValueChanged(ABS_RZ, 0);
    }

    if (dpadUp_ || dpadDown_ || dpadLeft_ || dpadRight_ || hatX_ != 0 || hatY_ != 0) {
        dpadUp_ = false;
        dpadDown_ = false;
        dpadLeft_ = false;
        dpadRight_ = false;
        hatX_ = 0;
        hatY_ = 0;
        emit dpadStateChanged(false, false, false, false);
    }

    if (leftStickX_ != 0 || leftStickY_ != 0) {
        leftStickX_ = 0;
        leftStickY_ = 0;
        emit leftStickChanged(0, 0);
    }

    if (rightStickX_ != 0 || rightStickY_ != 0) {
        rightStickX_ = 0;
        rightStickY_ = 0;
        emit rightStickChanged(0, 0);
    }

    if (controller_.isReady()) {
        controller_.resetAll();
    }
}

void ControllerState::loadSettings()
{
    QSettings settings(QString::fromLatin1(kSettingsOrg), QString::fromLatin1(kSettingsApp));
    const int savedMode = settings.value(
        QString::fromLatin1(kRightStickModeKey),
        static_cast<int>(RightStickMode::HoldLbWhileDragging)).toInt();

    rightStickMode_ = (savedMode == static_cast<int>(RightStickMode::Normal))
        ? RightStickMode::Normal
        : RightStickMode::HoldLbWhileDragging;

    noFocusOverlay_ = settings.value(QString::fromLatin1(kNoFocusOverlayKey), true).toBool();
}

void ControllerState::saveSettings() const
{
    QSettings settings(QString::fromLatin1(kSettingsOrg), QString::fromLatin1(kSettingsApp));
    settings.setValue(QString::fromLatin1(kRightStickModeKey), static_cast<int>(rightStickMode_));
    settings.setValue(QString::fromLatin1(kNoFocusOverlayKey), noFocusOverlay_);
}

void ControllerState::reconcileButtonState(int buttonCode)
{
    bool desired = manualButtons_.value(buttonCode, false);
    if (buttonCode == BTN_TL) {
        desired = desired || rightStickAutoLbActive_;
    }

    const bool current = effectiveButtons_.value(buttonCode, false);
    if (desired == current) {
        return;
    }

    effectiveButtons_[buttonCode] = desired;
    if (controller_.isReady() && !controller_.setButton(buttonCode, desired)) {
        emit backendError(controller_.errorString());
    }
    emit buttonStateChanged(buttonCode, desired);
}
