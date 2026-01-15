#include "imagelabel.h"

#include <QPainter>
#include <QMouseEvent>
#include <QResizeEvent>

ImageLabel::ImageLabel(QWidget *parent)
    : QLabel(parent)
    , m_isDrawing(false)
    , m_hasSelection(false)
{
    setMouseTracking(true);
    setCursor(Qt::CrossCursor);
}

void ImageLabel::setImage(const QPixmap &pixmap)
{
    m_originalPixmap = pixmap;
    m_hasSelection = false;
    m_selectionRect = QRect();
    updateScaledPixmap();
    update();
}

void ImageLabel::setRectangles(const QVector<DisplayRect> &rects)
{
    m_rectangles = rects;
    update();
}

void ImageLabel::clearRectangles()
{
    m_rectangles.clear();
    update();
}

void ImageLabel::updateScaledPixmap()
{
    if (m_originalPixmap.isNull()) {
        m_scaledPixmap = QPixmap();
        m_imageRect = QRect();
        return;
    }

    QSize labelSize = size();
    m_scaledPixmap = m_originalPixmap.scaled(labelSize, Qt::KeepAspectRatio, Qt::SmoothTransformation);

    int x = (labelSize.width() - m_scaledPixmap.width()) / 2;
    int y = (labelSize.height() - m_scaledPixmap.height()) / 2;
    m_imageRect = QRect(x, y, m_scaledPixmap.width(), m_scaledPixmap.height());
}

/**
 * Convert widget coordinates to original image coordinates.
 * Accounts for image scaling and centering within the widget.
 */
QPoint ImageLabel::mapToImage(const QPoint &widgetPos) const
{
    if (m_originalPixmap.isNull() || m_scaledPixmap.isNull()) {
        return QPoint();
    }

    // Offset from image origin within widget
    int x = widgetPos.x() - m_imageRect.x();
    int y = widgetPos.y() - m_imageRect.y();

    // Scale factor from scaled image to original
    double scaleX = static_cast<double>(m_originalPixmap.width()) / m_scaledPixmap.width();
    double scaleY = static_cast<double>(m_originalPixmap.height()) / m_scaledPixmap.height();

    int imgX = static_cast<int>(x * scaleX);
    int imgY = static_cast<int>(y * scaleY);

    // Clamp to image bounds
    imgX = qBound(0, imgX, m_originalPixmap.width());
    imgY = qBound(0, imgY, m_originalPixmap.height());

    return QPoint(imgX, imgY);
}

/**
 * Convert original image coordinates to widget coordinates.
 * Used for drawing stored rectangles at correct positions on scaled image.
 */
QRect ImageLabel::mapToWidget(const QRect &imageRect) const
{
    if (m_originalPixmap.isNull() || m_scaledPixmap.isNull()) {
        return QRect();
    }

    // Scale factor from original to scaled image
    double scaleX = static_cast<double>(m_scaledPixmap.width()) / m_originalPixmap.width();
    double scaleY = static_cast<double>(m_scaledPixmap.height()) / m_originalPixmap.height();

    // Scale and offset to widget coordinates
    int x = static_cast<int>(imageRect.x() * scaleX) + m_imageRect.x();
    int y = static_cast<int>(imageRect.y() * scaleY) + m_imageRect.y();
    int w = static_cast<int>(imageRect.width() * scaleX);
    int h = static_cast<int>(imageRect.height() * scaleY);

    return QRect(x, y, w, h);
}

QRect ImageLabel::getSelectedRect() const
{
    return m_selectionRect;
}

void ImageLabel::setSelection(const QRect &rect)
{
    m_selectionRect = rect;
    m_hasSelection = true;
    update();
}

void ImageLabel::clearSelection()
{
    m_hasSelection = false;
    m_selectionRect = QRect();
    update();
}

bool ImageLabel::hasSelection() const
{
    return m_hasSelection;
}

void ImageLabel::paintEvent(QPaintEvent *event)
{
    Q_UNUSED(event);

    QPainter painter(this);
    painter.fillRect(rect(), QColor("#2d2d2d"));

    if (!m_scaledPixmap.isNull()) {
        painter.drawPixmap(m_imageRect.topLeft(), m_scaledPixmap);
    } else {
        painter.setPen(Qt::white);
        painter.drawText(rect(), Qt::AlignCenter, "No frames loaded");
        return;
    }

    // Draw all stored rectangles (other objects)
    for (const DisplayRect &dr : m_rectangles) {
        QRect widgetRect = mapToWidget(dr.rect);
        if (!widgetRect.isNull() && widgetRect.isValid()) {
            QColor fillColor = dr.color;
            fillColor.setAlpha(dr.isActive ? 50 : 20);

            painter.setPen(QPen(dr.color, dr.isActive ? 3 : 2, Qt::SolidLine));
            painter.setBrush(fillColor);
            painter.drawRect(widgetRect);

            // Draw label
            if (!dr.label.isEmpty()) {
                painter.setPen(Qt::white);
                QFont font = painter.font();
                font.setBold(true);
                painter.setFont(font);

                QRect textRect(widgetRect.x(), widgetRect.y() - 18, widgetRect.width(), 16);
                painter.fillRect(textRect, dr.color);
                painter.drawText(textRect, Qt::AlignCenter, dr.label);
            }
        }
    }

    // Draw current selection rectangle (being drawn)
    QRect drawRect;
    if (m_isDrawing) {
        QPoint imgStart = mapToImage(m_startPoint);
        QPoint imgEnd = mapToImage(m_endPoint);
        QRect imgRect = QRect(imgStart, imgEnd).normalized();
        drawRect = mapToWidget(imgRect);
    } else if (m_hasSelection) {
        drawRect = mapToWidget(m_selectionRect);
    }

    if (!drawRect.isNull() && drawRect.isValid()) {
        painter.setPen(QPen(Qt::green, 2, Qt::DashLine));
        painter.setBrush(QColor(0, 255, 0, 30));
        painter.drawRect(drawRect);
    }
}

void ImageLabel::mousePressEvent(QMouseEvent *event)
{
    if (event->button() == Qt::LeftButton && m_imageRect.contains(event->pos())) {
        m_isDrawing = true;
        m_startPoint = event->pos();
        m_endPoint = event->pos();
        m_hasSelection = false;
        update();
    }
}

void ImageLabel::mouseMoveEvent(QMouseEvent *event)
{
    if (m_isDrawing) {
        m_endPoint = event->pos();

        QPoint imgStart = mapToImage(m_startPoint);
        QPoint imgEnd = mapToImage(m_endPoint);
        QRect currentRect = QRect(imgStart, imgEnd).normalized();

        emit selectionChanged(currentRect);
        update();
    }
}

void ImageLabel::mouseReleaseEvent(QMouseEvent *event)
{
    if (event->button() == Qt::LeftButton && m_isDrawing) {
        m_isDrawing = false;
        m_endPoint = event->pos();

        QPoint imgStart = mapToImage(m_startPoint);
        QPoint imgEnd = mapToImage(m_endPoint);
        m_selectionRect = QRect(imgStart, imgEnd).normalized();

        if (m_selectionRect.width() > 5 && m_selectionRect.height() > 5) {
            m_hasSelection = true;
            emit selectionFinished(m_selectionRect);
        } else {
            m_hasSelection = false;
            m_selectionRect = QRect();
        }

        update();
    }
}

void ImageLabel::resizeEvent(QResizeEvent *event)
{
    QLabel::resizeEvent(event);
    updateScaledPixmap();
    update();
}
