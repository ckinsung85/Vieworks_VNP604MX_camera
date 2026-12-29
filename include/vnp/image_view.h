#pragma once

#include <QImage>
#include <QPoint>
#include <QRect>
#include <QWidget>

namespace vnp {

class ImageView : public QWidget {
    Q_OBJECT

public:
    explicit ImageView(QWidget *parent = nullptr);

    void setImage(const QImage &image);
    void setFit();
    void setActualSize();
    double zoom() const;
    QRect selectedRect() const;
    QPoint imagePoint(const QPoint &widgetPoint) const;

signals:
    void selectionChanged(const QRect &rect);

protected:
    void paintEvent(QPaintEvent *event) override;
    void mousePressEvent(QMouseEvent *event) override;
    void mouseMoveEvent(QMouseEvent *event) override;
    void mouseReleaseEvent(QMouseEvent *event) override;
    void wheelEvent(QWheelEvent *event) override;
    void keyPressEvent(QKeyEvent *event) override;
    void resizeEvent(QResizeEvent *event) override;

private:
    double fitScale() const;
    QPointF origin() const;
    QPointF imagePointF(const QPointF &widgetPoint) const;
    void clampCenter();
    QRectF widgetRect(const QRect &imageRect) const;

    QImage image_;
    QRect selected_;
    double scale_ = 1.0;
    bool fit_ = true;
    QPointF center_;
    bool selecting_ = false;
    bool panning_ = false;
    QPoint selectionStart_;
    QPoint selectionCurrent_;
    QPoint panLast_;
};

}  // namespace vnp
