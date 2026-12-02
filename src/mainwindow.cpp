#include "mainwindow.h"

#include "widgets/xboxcontrollerwidget.h"

#include <QCheckBox>
#include <QCloseEvent>
#include <QEvent>
#include <QFrame>
#include <QHBoxLayout>
#include <QLabel>
#include <QPushButton>
#include <QVBoxLayout>

#include <linux/input-event-codes.h>

MainWindow::MainWindow(QWidget *parent)
    : QWidget(parent)
    , state_(controller_, this)
{
    setWindowTitle(QStringLiteral("QtPad — Virtual Xbox 360 Controller"));
    setMinimumSize(780, 560);
    resize(880, 620);

    applyWindowFocusMode(state_.noFocusOverlay());

    auto *rootLayout = new QVBoxLayout(this);
    rootLayout->setContentsMargins(16, 12, 16, 12);
    rootLayout->setSpacing(10);

    // Compact top control bar
    auto *topBar = new QFrame(this);
    topBar->setObjectName(QStringLiteral("topBar"));
    auto *topBarLayout = new QHBoxLayout(topBar);
    topBarLayout->setContentsMargins(12, 8, 12, 8);
    topBarLayout->setSpacing(14);

    holdLbModeCheck_ = new QCheckBox(QStringLiteral("Hold LB While Dragging"), topBar);
    holdLbModeCheck_->setChecked(state_.rightStickMode() == ControllerState::RightStickMode::HoldLbWhileDragging);
    holdLbModeCheck_->setToolTip(QStringLiteral(
        "Aktywny (domyślnie): przeciąganie prawego analoga automatycznie wciska i trzyma LB.\n"
        "Wyłączony (Normal Mode): prawy analog działa niezależnie bez wciskania LB."));

    noFocusOverlayCheck_ = new QCheckBox(QStringLiteral("No-Focus Overlay"), topBar);
    noFocusOverlayCheck_->setChecked(state_.noFocusOverlay());
    noFocusOverlayCheck_->setToolTip(QStringLiteral(
        "Aktywny (domyślnie): okno pozostaje na wierzchu i nie odbiera fokusu grze (np. victory.exe) podczas klikania.\n"
        "Uwaga: gra powinna działać w trybie okna lub Borderless Windowed."));

    auto *modeBadge = new QLabel(topBar);
    modeBadge->setObjectName(QStringLiteral("modeBadge"));
    const auto updateModeBadge = [modeBadge](ControllerState::RightStickMode mode) {
        if (mode == ControllerState::RightStickMode::HoldLbWhileDragging) {
            modeBadge->setText(QStringLiteral("RS: Hold LB"));
            modeBadge->setStyleSheet(QStringLiteral("color: #c084fc; font-weight: 700;"));
        } else {
            modeBadge->setText(QStringLiteral("RS: Normal"));
            modeBadge->setStyleSheet(QStringLiteral("color: #38bdf8; font-weight: 700;"));
        }
    };
    updateModeBadge(state_.rightStickMode());

    resetButton_ = new QPushButton(QStringLiteral("Reset"), topBar);
    resetButton_->setCursor(Qt::PointingHandCursor);
    resetButton_->setToolTip(QStringLiteral("Natychmiast zwalnia wszystkie przyciski, spusty i zeruje analogi."));

    topBarLayout->addWidget(holdLbModeCheck_);
    topBarLayout->addWidget(noFocusOverlayCheck_);
    topBarLayout->addStretch(1);
    topBarLayout->addWidget(modeBadge);
    topBarLayout->addWidget(resetButton_);

    // Main interactive Xbox 360 controller canvas
    controllerWidget_ = new XboxControllerWidget(state_, this);

    // Compact bottom status & live axis readout bar
    auto *bottomBar = new QFrame(this);
    bottomBar->setObjectName(QStringLiteral("bottomBar"));
    auto *bottomLayout = new QHBoxLayout(bottomBar);
    bottomLayout->setContentsMargins(12, 6, 12, 6);
    bottomLayout->setSpacing(12);

    statusLabel_ = new QLabel(bottomBar);
    statusLabel_->setTextInteractionFlags(Qt::TextSelectableByMouse);

    telemetryLabel_ = new QLabel(bottomBar);
    telemetryLabel_->setAlignment(Qt::AlignRight | Qt::AlignVCenter);
    telemetryLabel_->setObjectName(QStringLiteral("telemetryLabel"));

    bottomLayout->addWidget(statusLabel_, 1);
    bottomLayout->addWidget(telemetryLabel_);

    rootLayout->addWidget(topBar);
    rootLayout->addWidget(controllerWidget_, 1);
    rootLayout->addWidget(bottomBar);

    setStyleSheet(QStringLiteral(R"(
        QWidget {
            background: #090e1a;
            color: #e2e8f0;
            font-family: "Noto Sans", "DejaVu Sans", sans-serif;
            font-size: 13px;
        }
        QFrame#topBar, QFrame#bottomBar {
            background: #111827;
            border: 1px solid #1f2937;
            border-radius: 10px;
        }
        QCheckBox {
            spacing: 8px;
            font-weight: 600;
            color: #f1f5f9;
        }
        QCheckBox::indicator {
            width: 18px;
            height: 18px;
            border-radius: 5px;
            border: 1px solid #475569;
            background: #0f172a;
        }
        QCheckBox::indicator:checked {
            background: #a855f7;
            border-color: #c084fc;
        }
        QPushButton {
            background: #1e293b;
            border: 1px solid #334155;
            border-radius: 7px;
            padding: 5px 14px;
            font-weight: 600;
            color: #f8fafc;
        }
        QPushButton:hover {
            background: #273449;
            border-color: #475569;
        }
        QPushButton:pressed {
            background: #0f172a;
        }
        QLabel#telemetryLabel {
            font-family: "JetBrains Mono", "DejaVu Sans Mono", monospace;
            font-size: 12px;
            color: #94a3b8;
        }
    )"));

    connect(holdLbModeCheck_, &QCheckBox::toggled, this, [this](bool checked) {
        state_.setRightStickMode(
            checked ? ControllerState::RightStickMode::HoldLbWhileDragging
                    : ControllerState::RightStickMode::Normal);
    });

    connect(noFocusOverlayCheck_, &QCheckBox::toggled, &state_, &ControllerState::setNoFocusOverlay);

    connect(&state_, &ControllerState::rightStickModeChanged, this, updateModeBadge);
    connect(&state_, &ControllerState::noFocusOverlayChanged, this, &MainWindow::applyWindowFocusMode);

    connect(resetButton_, &QPushButton::clicked, &state_, &ControllerState::releaseAll);

    connect(&state_, &ControllerState::leftStickChanged, this, &MainWindow::updateTelemetryLabels);
    connect(&state_, &ControllerState::rightStickChanged, this, &MainWindow::updateTelemetryLabels);
    connect(&state_, &ControllerState::buttonStateChanged, this, &MainWindow::updateTelemetryLabels);
    connect(&state_, &ControllerState::triggerValueChanged, this, &MainWindow::updateTelemetryLabels);

    connect(&state_, &ControllerState::backendError, this, [this](const QString &msg) {
        statusLabel_->setText(QStringLiteral("Błąd zapisu uinput: %1").arg(msg));
        statusLabel_->setStyleSheet(QStringLiteral("color: #f87171;"));
    });

    if (controller_.isReady()) {
        statusLabel_->setText(QStringLiteral("uinput gotowy: QtPad Xbox Virtual Controller (045e:028e)"));
        statusLabel_->setStyleSheet(QStringLiteral("color: #34d399; font-weight: 600;"));
    } else {
        statusLabel_->setText(QStringLiteral("Brak dostępu do /dev/uinput (%1) — sprawdź uprawnienia grupy input.").arg(controller_.errorString()));
        statusLabel_->setStyleSheet(QStringLiteral("color: #f87171; font-weight: 600;"));
        controllerWidget_->setControlsEnabled(false);
    }

    updateTelemetryLabels();
}

void MainWindow::changeEvent(QEvent *event)
{
    if (event->type() == QEvent::WindowDeactivate && !state_.noFocusOverlay()) {
        state_.releaseAll();
    }
    QWidget::changeEvent(event);
}

void MainWindow::closeEvent(QCloseEvent *event)
{
    state_.releaseAll();
    QWidget::closeEvent(event);
}

void MainWindow::applyWindowFocusMode(bool noFocusOverlay)
{
    setAttribute(Qt::WA_ShowWithoutActivating, noFocusOverlay);
    setAttribute(Qt::WA_X11DoNotAcceptFocus, noFocusOverlay);

    const Qt::WindowFlags targetFlags = noFocusOverlay
        ? (Qt::Window | Qt::WindowStaysOnTopHint | Qt::WindowDoesNotAcceptFocus)
        : Qt::Window;

    if (windowFlags() != targetFlags) {
        const bool wasVisible = isVisible();
        setWindowFlags(targetFlags);
        if (wasVisible) {
            show();
            raise();
        }
    }
}

void MainWindow::updateTelemetryLabels()
{
    const QString lbFlag = state_.isButtonActive(BTN_TL) ? QStringLiteral("ON") : QStringLiteral("OFF");
    telemetryLabel_->setText(QStringLiteral("LS:(%1,%2)  RS:(%3,%4)  LB:%5  LT:%6  RT:%7")
                                 .arg(state_.leftStickX())
                                 .arg(state_.leftStickY())
                                 .arg(state_.rightStickX())
                                 .arg(state_.rightStickY())
                                 .arg(lbFlag)
                                 .arg(state_.triggerValue(ABS_Z))
                                 .arg(state_.triggerValue(ABS_RZ)));
}
