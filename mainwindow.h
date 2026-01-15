#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>
#include <QPushButton>
#include <QLabel>
#include <QProgressBar>
#include <QSlider>
#include <QStringList>
#include <QRect>
#include <QPixmap>
#include <QCache>
#include <QMap>
#include <QTimer>
#include <QSpinBox>
#include <QComboBox>
#include <QListWidget>
#include <QColor>

#include <opencv2/opencv.hpp>
#include <opencv2/tracking.hpp>

class ImageLabel;

struct TrackedObject {
    int id;
    int classId;
    QMap<int, QRect> frames;  // frame index -> bounding box
};

class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    explicit MainWindow(QWidget *parent = nullptr);
    ~MainWindow() = default;

private slots:
    void openVideo();
    void previousFrame();
    void nextFrame();
    void sliderChanged(int value);
    void onSelectionChanged(const QRect &rect);
    void onSelectionFinished(const QRect &rect);
    void clearSelection();
    void saveAnnotations();
    void startTracking();
    void stopTracking();
    void playVideo();
    void stopVideo();
    void onPlayTimer();
    void makeVideo();
    void addObject();
    void deleteObject();
    void onObjectSelected(int index);
    void onClassChanged(int index);
    void addClass();
    void exportCVAT();
    void exportMOT();

private:
    void extractFrames(const QString &videoPath);
    void loadFrameList(const QString &directory);
    void displayFrame(int index);
    void updateNavigationState();
    void preloadFrames(int centerIndex);
    QPixmap* getFrame(int index);
    void loadAnnotations();
    void loadClasses();
    void saveClasses();
    QString rectToYolo(const QRect &rect, int classId, int imageWidth, int imageHeight);
    cv::Mat loadCvImage(int index);
    void trackToFrame(int targetIndex);
    void updateObjectList();
    QColor getColorForObject(int objectId);
    int getNextObjectId();

    QPushButton *m_openButton;
    QLabel *m_statusLabel;
    QProgressBar *m_progressBar;

    ImageLabel *m_imageLabel;
    QPushButton *m_prevButton;
    QPushButton *m_nextButton;
    QSlider *m_frameSlider;
    QLabel *m_frameCountLabel;

    QPushButton *m_clearSelectionButton;
    QPushButton *m_saveAnnotationsButton;
    QPushButton *m_makeVideoButton;
    QPushButton *m_trackButton;
    QPushButton *m_stopTrackButton;
    QPushButton *m_playButton;
    QPushButton *m_stopPlayButton;
    QSpinBox *m_fpsSpinBox;
    QLabel *m_selectionLabel;
    QLabel *m_annotationCountLabel;

    // Multi-object controls
    QListWidget *m_objectList;
    QPushButton *m_addObjectButton;
    QPushButton *m_deleteObjectButton;
    QComboBox *m_classComboBox;
    QPushButton *m_addClassButton;

    // Export buttons
    QPushButton *m_exportCVATButton;
    QPushButton *m_exportMOTButton;

    QStringList m_framePaths;
    int m_currentFrame;
    QString m_outputDir;
    QRect m_selectedRect;

    QCache<int, QPixmap> m_frameCache;
    static const int CACHE_SIZE = 50;

    // Multi-object tracking
    QMap<int, TrackedObject> m_objects;  // object ID -> TrackedObject
    int m_currentObjectId;
    QStringList m_classNames;

    cv::Ptr<cv::Tracker> m_tracker;
    bool m_isTracking;
    int m_trackStartFrame;

    QTimer *m_playTimer;
    bool m_isPlaying;
};

#endif // MAINWINDOW_H
