#include "vnp/image_view.h"

#include <QKeyEvent>
#include <QMouseEvent>
#include <QPainter>
#include <QPaintEvent>
#include <QWheelEvent>

#include <algorithm>
#include <cmath>

namespace vnp {

ImageView::ImageView(QWidget *parent) : QWidget(parent) {
    setFocusPolicy(Qt::StrongFocus);
    setMouseTracking(true);
    setMinimumSize(320, 240);
}

void ImageView::setImage(const QImage &image) {
    const bool dimensionsChanged = image.size() != image_.size();
    image_ = image;
    if (dimensionsChanged) {
        const bool hadSelection = selected_.isValid() && !selected_.isEmpty();
        selected_ = QRect();
        if (hadSelection) emit selectionChanged(selected_);
        setFit();
    } else if (!image_.isNull()) {
        selected_ = selected_.intersected(QRect(QPoint(0, 0), image_.size()));
        clampCenter();
    }
    update();
}

void ImageView::setFit() {
    fit_ = true;
    scale_ = fitScale();
    if (!image_.isNull()) center_ = QRectF(image_.rect()).center();
    update();
}

void ImageView::setActualSize() {
    if (image_.isNull()) return;
    fit_ = false;
    scale_ = 1.0;
    if (selected_.isValid() && !selected_.isEmpty()) center_ = QRectF(selected_).center();
    clampCenter();
    update();
}

double ImageView::zoom() const {
    return image_.isNull() ? 1.0 : scale_;
}

QRect ImageView::selectedRect() const {
    return selected_;
}

QPoint ImageView::imagePoint(const QPoint &widgetPoint) const {
    if (image_.isNull()) return QPoint(0, 0);
    const QPointF point = imagePointF(widgetPoint);
    const int x = std::max(0, std::min(image_.width() - 1, static_cast<int>(std::floor(point.x()))));
    const int y = std::max(0, std::min(image_.height() - 1, static_cast<int>(std::floor(point.y()))));
    return QPoint(x, y);
}

double ImageView::fitScale() const {
    if (image_.isNull() || width() <= 0 || height() <= 0) return 1.0;
    return std::min(static_cast<double>(width()) / image_.width(),
                    static_cast<double>(height()) / image_.height());
}

QPointF ImageView::origin() const {
    if (fit_) {
        return QPointF((width() - image_.width() * scale_) / 2.0,
                       (height() - image_.height() * scale_) / 2.0);
    }
    return QPointF(width() / 2.0, height() / 2.0) - center_ * scale_;
}

QPointF ImageView::imagePointF(const QPointF &widgetPoint) const {
    if (image_.isNull()) return QPointF();
    return (widgetPoint - origin()) / scale_;
}

void ImageView::clampCenter() {
    if (image_.isNull()) return;
    const double halfWidth = width() / (2.0 * scale_);
    const double halfHeight = height() / (2.0 * scale_);
    const double minX = halfWidth;
    const double maxX = image_.width() - halfWidth;
    const double minY = halfHeight;
    const double maxY = image_.height() - halfHeight;
    center_.setX(minX > maxX ? image_.width() / 2.0 : std::max(minX, std::min(center_.x(), maxX)));
    center_.setY(minY > maxY ? image_.height() / 2.0 : std::max(minY, std::min(center_.y(), maxY)));
}

QRectF ImageView::widgetRect(const QRect &imageRect) const {
    const QPointF topLeft = QPointF(imageRect.topLeft()) * scale_ + origin();
    return QRectF(topLeft, QSizeF(imageRect.size()) * scale_);
}

void ImageView::paintEvent(QPaintEvent *) {
    QPainter painter(this);
    painter.fillRect(rect(), QColor(28, 30, 34));
    if (image_.isNull()) {
        painter.setPen(Qt::white);
        painter.drawText(rect(), Qt::AlignCenter, "Waiting for camera frames");
        return;
    }
    painter.setRenderHint(QPainter::SmoothPixmapTransform, false);
    if (fit_) {
        painter.drawImage(QRectF(origin(), QSizeF(image_.size()) * scale_), image_);
    } else {
        const QRectF source(center_.x() - width() / (2.0 * scale_),
                            center_.y() - height() / (2.0 * scale_),
                            width() / scale_, height() / scale_);
        painter.drawImage(QRectF(0, 0, width(), height()), image_, source);
    }
    if (selected_.isValid() && !selected_.isEmpty()) {
        painter.setPen(QPen(QColor(0, 220, 255), 1, Qt::DashLine));
        painter.drawRect(widgetRect(selected_));
    }
    if (selecting_) {
        painter.setPen(QPen(QColor(255, 190, 0), 1));
        painter.drawRect(QRect(selectionStart_, selectionCurrent_).normalized());
    }
}

void ImageView::mousePressEvent(QMouseEvent *event) {
    if (image_.isNull()) return;
    if (event->button() == Qt::LeftButton) {
        selecting_ = true;
        selectionStart_ = selectionCurrent_ = event->pos();
        update();
        event->accept();
    } else if (event->button() == Qt::MiddleButton) {
        panning_ = true;
        panLast_ = event->pos();
        setCursor(Qt::ClosedHandCursor);
        event->accept();
    }
}

void ImageView::mouseMoveEvent(QMouseEvent *event) {
    if (selecting_) {
        selectionCurrent_ = event->pos();
        update();
    } else if (panning_ && !fit_) {
        center_ -= QPointF(event->pos() - panLast_) / scale_;
        panLast_ = event->pos();
        clampCenter();
        update();
    }
}

void ImageView::mouseReleaseEvent(QMouseEvent *event) {
    if (event->button() == Qt::LeftButton && selecting_) {
        selecting_ = false;
        const QPoint first = imagePoint(selectionStart_);
        const QPoint second = imagePoint(event->pos());
        QRect selection(std::min(first.x(), second.x()), std::min(first.y(), second.y()),
                        std::abs(second.x() - first.x()), std::abs(second.y() - first.y()));
        selection = selection.intersected(image_.rect());
        if (selection.width() >= 2 && selection.height() >= 2) {
            selected_ = selection;
            center_ = QRectF(selected_).center();
            scale_ = std::min(1.0, std::min(static_cast<double>(width()) / selected_.width(),
                                            static_cast<double>(height()) / selected_.height()));
            fit_ = false;
            clampCenter();
            emit selectionChanged(selected_);
        }
        update();
        event->accept();
    } else if (event->button() == Qt::MiddleButton && panning_) {
        panning_ = false;
        unsetCursor();
        event->accept();
    }
}

void ImageView::wheelEvent(QWheelEvent *event) {
    if (image_.isNull() || event->angleDelta().y() == 0) return;
    const QPointF position = event->position();
    const QPointF anchor = imagePointF(position);
    const double steps = event->angleDelta().y() / 120.0;
    const double requested = scale_ * std::pow(1.25, steps);
    const double updated = std::max(fitScale(), std::min(16.0, requested));
    center_ = anchor + (QPointF(width() / 2.0, height() / 2.0) - position) / updated;
    scale_ = updated;
    fit_ = std::abs(scale_ - fitScale()) < 1e-9;
    if (fit_) center_ = QRectF(image_.rect()).center();
    clampCenter();
    update();
    event->accept();
}

void ImageView::keyPressEvent(QKeyEvent *event) {
    if (event->key() == Qt::Key_Escape) {
        setFit();
        event->accept();
        return;
    }
    QWidget::keyPressEvent(event);
}

void ImageView::resizeEvent(QResizeEvent *event) {
    QWidget::resizeEvent(event);
    if (fit_) {
        scale_ = fitScale();
    } else {
        scale_ = std::max(scale_, fitScale());
        clampCenter();
    }
    update();
}

}  // namespace vnp
