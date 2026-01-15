#ifndef IMAGELABEL_H
#define IMAGELABEL_H

#include <QLabel>
#include <QPixmap>
#include <QRect>
#include <QPoint>
#include <QColor>
#include <QVector>

struct DisplayRect {
    QRect rect;
    QColor color;
    QString label;
    bool isActive;
};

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
    void updateScaledPixmap();
    QPoint mapToImage(const QPoint &widgetPos) const;
    QRect mapToWidget(const QRect &imageRect) const;

    QPixmap m_originalPixmap;
    QPixmap m_scaledPixmap;
    QRect m_imageRect;

    bool m_isDrawing;
    QPoint m_startPoint;
    QPoint m_endPoint;
    QRect m_selectionRect;
    bool m_hasSelection;

    QVector<DisplayRect> m_rectangles;
};

#endif // IMAGELABEL_H
