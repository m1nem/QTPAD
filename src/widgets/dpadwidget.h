#pragma once

#include <QColor>
#include <QWidget>

class DPadWidget final : public QWidget
{
    Q_OBJECT

public:
    explicit DPadWidget(const QColor &accentColor, QWidget *parent = nullptr);

    void setVisualDirections(bool up, bool down, bool left, bool right);
    void resetInteraction();

signals:
    void directionsChanged(bool up, bool down, bool left, bool right);

protected:
    void paintEvent(QPaintEvent *event) override;
    void mousePressEvent(QMouseEvent *event) override;
    void mouseMoveEvent(QMouseEvent *event) override;
    void mouseReleaseEvent(QMouseEvent *event) override;
    void focusOutEvent(QFocusEvent *event) override;
    void enterEvent(QEvent *event) override;
    void leaveEvent(QEvent *event) override;

private:
    void detectDirectionsAt(const QPoint &pos, bool &up, bool &down, bool &left, bool &right) const;
    void emitCombinedDirections();

    QColor accentColor_;

    bool draggingLmb_ = false;
    bool hovered_ = false;

    bool lmbUp_ = false;
    bool lmbDown_ = false;
    bool lmbLeft_ = false;
    bool lmbRight_ = false;

    bool lockUp_ = false;
    bool lockDown_ = false;
    bool lockLeft_ = false;
    bool lockRight_ = false;

    bool visUp_ = false;
    bool visDown_ = false;
    bool visLeft_ = false;
    bool visRight_ = false;
};
