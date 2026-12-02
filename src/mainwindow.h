#pragma once

#include "controllerstate.h"
#include "virtualxboxcontroller.h"

#include <QWidget>

class QCheckBox;
class QCloseEvent;
class QEvent;
class QLabel;
class QPushButton;
class XboxControllerWidget;

class MainWindow final : public QWidget
{
    Q_OBJECT

public:
    explicit MainWindow(QWidget *parent = nullptr);

protected:
    void changeEvent(QEvent *event) override;
    void closeEvent(QCloseEvent *event) override;

private:
    void applyWindowFocusMode(bool noFocusOverlay);
    void updateTelemetryLabels();

    VirtualXboxController controller_;
    ControllerState state_;

    XboxControllerWidget *controllerWidget_ = nullptr;
    QCheckBox *holdLbModeCheck_ = nullptr;
    QCheckBox *noFocusOverlayCheck_ = nullptr;
    QPushButton *resetButton_ = nullptr;
    QLabel *statusLabel_ = nullptr;
    QLabel *telemetryLabel_ = nullptr;
};
