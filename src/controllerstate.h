#pragma once

#include <QHash>
#include <QObject>
#include <QString>

class VirtualXboxController;

class ControllerState final : public QObject
{
    Q_OBJECT

public:
    enum class RightStickMode {
        Normal = 0,
        HoldLbWhileDragging = 1
    };
    Q_ENUM(RightStickMode)

    explicit ControllerState(VirtualXboxController &controller, QObject *parent = nullptr);

    RightStickMode rightStickMode() const;
    void setRightStickMode(RightStickMode mode);

    bool noFocusOverlay() const;
    void setNoFocusOverlay(bool enabled);

    bool isButtonActive(int buttonCode) const;
    int triggerValue(int axisCode) const;

    int leftStickX() const;
    int leftStickY() const;
    int rightStickX() const;
    int rightStickY() const;

    bool dpadUp() const;
    bool dpadDown() const;
    bool dpadLeft() const;
    bool dpadRight() const;

public slots:
    void setManualButtonState(int buttonCode, bool pressed);
    void setTriggerValue(int axisCode, int value);
    void setDPadDirections(bool up, bool down, bool left, bool right);

    void setLeftStickPosition(int x, int y);
    void onLeftStickDragEnded();

    void onRightStickDragStarted();
    void setRightStickPosition(int x, int y);
    void onRightStickDragEnded();

    void releaseAll();

signals:
    void rightStickModeChanged(ControllerState::RightStickMode mode);
    void noFocusOverlayChanged(bool enabled);
    void buttonStateChanged(int buttonCode, bool active);
    void triggerValueChanged(int axisCode, int value);
    void dpadStateChanged(bool up, bool down, bool left, bool right);
    void leftStickChanged(int x, int y);
    void rightStickChanged(int x, int y);
    void backendError(const QString &message);

private:
    void loadSettings();
    void saveSettings() const;
    void reconcileButtonState(int buttonCode);

    VirtualXboxController &controller_;
    RightStickMode rightStickMode_ = RightStickMode::HoldLbWhileDragging;
    bool noFocusOverlay_ = true;

    QHash<int, bool> manualButtons_;
    QHash<int, bool> effectiveButtons_;

    bool rightStickDragging_ = false;
    bool rightStickAutoLbActive_ = false;

    int leftStickX_ = 0;
    int leftStickY_ = 0;
    int rightStickX_ = 0;
    int rightStickY_ = 0;

    int ltValue_ = 0;
    int rtValue_ = 0;

    bool dpadUp_ = false;
    bool dpadDown_ = false;
    bool dpadLeft_ = false;
    bool dpadRight_ = false;
    int hatX_ = 0;
    int hatY_ = 0;
};
