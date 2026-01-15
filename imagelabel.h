#ifndef IMAGELABEL_H
#define IMAGELABEL_H

#include <QLabel>
#include <QPixmap>
#include <QRect>
#include <QPoint>
#include <QColor>
#include <QVector>

/**
 * Rectangle to display on the image with styling information.
 */
struct DisplayRect {
    QRect rect;       // Bounding box in image coordinates
    QColor color;     // Border and fill color
    QString label;    // Text label (e.g., "1:person")
    bool isActive;    // If true, drawn with thicker border
};

/**
 * Custom QLabel widget for displaying images with interactive rectangle drawing.
 *
 * Handles:
 * - Scaled image display while maintaining aspect ratio
 * - Mouse-based rectangle selection
 * - Coordinate mapping between widget and original image space
 * - Drawing multiple colored bounding boxes with labels
 */
class ImageLabel : public QLabel
{
    Q_OBJECT

public:
    explicit ImageLabel(QWidget *parent = nullptr);

    void setImage(const QPixmap &pixmap);
    void setSelection(const QRect &rect);
    void setRectangles(const QVector<DisplayRect> &rects);
    QRect getSelectedRect() const;
    void clearSelection();
    void clearRectangles();
    bool hasSelection() const;

signals:
    void selectionChanged(const QRect &rect);
    void selectionFinished(const QRect &rect);

protected:
    void paintEvent(QPaintEvent *event) override;
    void mousePressEvent(QMouseEvent *event) override;
    void mouseMoveEvent(QMouseEvent *event) override;
    void mouseReleaseEvent(QMouseEvent *event) override;
    void resizeEvent(QResizeEvent *event) override;

private:
    void updateScaledPixmap();                          // Recalculate scaled image
    QPoint mapToImage(const QPoint &widgetPos) const;   // Widget coords -> image coords
    QRect mapToWidget(const QRect &imageRect) const;    // Image coords -> widget coords

    // Image data
    QPixmap m_originalPixmap;    // Full resolution original image
    QPixmap m_scaledPixmap;      // Scaled to fit widget
    QRect m_imageRect;           // Position of scaled image within widget

    // Drawing state
    bool m_isDrawing;            // Currently drawing a rectangle
    QPoint m_startPoint;         // Mouse press position (widget coords)
    QPoint m_endPoint;           // Current mouse position (widget coords)
    QRect m_selectionRect;       // Final selection (image coords)
    bool m_hasSelection;         // Whether a selection exists

    // Display rectangles from tracked objects
    QVector<DisplayRect> m_rectangles;
};

#endif // IMAGELABEL_H
