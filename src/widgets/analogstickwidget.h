#pragma once

#include <QColor>
#include <QString>
#include <QTimer>
#include <QWidget>

class AnalogStickWidget final : public QWidget
{
    Q_OBJECT

public:
    explicit AnalogStickWidget(const QString &label, const QColor &accentColor, QWidget *parent = nullptr);

    void resetVisual();

signals:
    void dragStarted();
    void stickMoved(int x, int y);
    void dragEnded();

protected:
    void paintEvent(QPaintEvent *event) override;
    void mousePressEvent(QMouseEvent *event) override;
    void mouseMoveEvent(QMouseEvent *event) override;
    void mouseReleaseEvent(QMouseEvent *event) override;
    void focusOutEvent(QFocusEvent *event) override;
    void enterEvent(QEvent *event) override;
    void leaveEvent(QEvent *event) override;

private:
    void updateFromCursor(const QPoint &pos);
    void finishDrag();
    void onReturnAnimationTick();

    QString label_;
    QColor accentColor_;
    bool dragging_ = false;
    bool hovered_ = false;

    qreal targetNormX_ = 0.0;
    qreal targetNormY_ = 0.0;
    qreal visualNormX_ = 0.0;
    qreal visualNormY_ = 0.0;

    QTimer returnTimer_;
};
