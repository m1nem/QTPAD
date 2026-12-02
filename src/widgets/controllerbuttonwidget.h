#pragma once

#include <QColor>
#include <QString>
#include <QWidget>

class ControllerButtonWidget final : public QWidget
{
    Q_OBJECT

public:
    enum class Shape {
        Circle,
        Pill,
        Shoulder
    };

    ControllerButtonWidget(
        int buttonCode,
        const QString &label,
        const QColor &accentColor,
        Shape shape = Shape::Circle,
        QWidget *parent = nullptr);

    int buttonCode() const;
    void setVisualActive(bool active);
    void resetInteraction();

signals:
    void manualStateChanged(int buttonCode, bool pressed);

protected:
    void paintEvent(QPaintEvent *event) override;
    void mousePressEvent(QMouseEvent *event) override;
    void mouseReleaseEvent(QMouseEvent *event) override;
    void focusOutEvent(QFocusEvent *event) override;
    void enterEvent(QEvent *event) override;
    void leaveEvent(QEvent *event) override;

private:
    void emitCombinedState();

    int buttonCode_;
    QString label_;
    QColor accentColor_;
    Shape shape_;

    bool lmbPressed_ = false;
    bool holdLocked_ = false;
    bool visualActive_ = false;
    bool hovered_ = false;
};
