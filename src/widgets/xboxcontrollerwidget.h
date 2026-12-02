#pragma once

#include <QHash>
#include <QRectF>
#include <QWidget>

class AnalogStickWidget;
class ControllerButtonWidget;
class ControllerState;
class DPadWidget;
class TriggerWidget;

class XboxControllerWidget final : public QWidget
{
    Q_OBJECT

public:
    explicit XboxControllerWidget(ControllerState &state, QWidget *parent = nullptr);

    void setControlsEnabled(bool enabled);

protected:
    void paintEvent(QPaintEvent *event) override;
    void resizeEvent(QResizeEvent *event) override;

private:
    QRectF computeControllerBounds() const;
    void layoutControls();
    void syncAllFromState();

    ControllerState &state_;

    AnalogStickWidget *leftStick_ = nullptr;
    AnalogStickWidget *rightStick_ = nullptr;
    DPadWidget *dpad_ = nullptr;

    TriggerWidget *ltTrigger_ = nullptr;
    TriggerWidget *rtTrigger_ = nullptr;

    ControllerButtonWidget *lbButton_ = nullptr;
    ControllerButtonWidget *rbButton_ = nullptr;

    ControllerButtonWidget *aButton_ = nullptr;
    ControllerButtonWidget *bButton_ = nullptr;
    ControllerButtonWidget *xButton_ = nullptr;
    ControllerButtonWidget *yButton_ = nullptr;

    ControllerButtonWidget *backButton_ = nullptr;
    ControllerButtonWidget *startButton_ = nullptr;
    ControllerButtonWidget *guideButton_ = nullptr;

    ControllerButtonWidget *lsClickButton_ = nullptr;
    ControllerButtonWidget *rsClickButton_ = nullptr;

    QHash<int, ControllerButtonWidget *> buttonMap_;
};
