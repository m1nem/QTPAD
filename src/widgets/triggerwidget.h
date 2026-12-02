#pragma once

#include <QColor>
#include <QString>
#include <QWidget>

class TriggerWidget final : public QWidget
{
    Q_OBJECT

public:
    TriggerWidget(int axisCode, const QString &label, const QColor &accentColor, QWidget *parent = nullptr);

    int axisCode() const;
    void setVisualValue(int value);
    void resetInteraction();

signals:
    void triggerValueChanged(int axisCode, int value);

protected:
    void paintEvent(QPaintEvent *event) override;
    void mousePressEvent(QMouseEvent *event) override;
    void mouseMoveEvent(QMouseEvent *event) override;
    void mouseReleaseEvent(QMouseEvent *event) override;
    void focusOutEvent(QFocusEvent *event) override;
    void enterEvent(QEvent *event) override;
    void leaveEvent(QEvent *event) override;

private:
    int valueFromPos(const QPoint &pos) const;

    int axisCode_;
    QString label_;
    QColor accentColor_;

    bool draggingLmb_ = false;
    bool draggingRmb_ = false;
    bool holdLocked_ = false;
    bool hovered_ = false;
    int value_ = 0;
};
