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

/**
 * Represents a tracked object with its annotations across frames.
 * Each object has a unique ID, a class/category, and bounding boxes per frame.
 */
struct TrackedObject {
    int id;                     // Unique object identifier
    int classId;                // Index into m_classNames
    QMap<int, QRect> frames;    // frame index -> bounding box
};

/**
 * Main application window for multi-object video annotation and tracking.
 *
 * Provides functionality for:
 * - Loading videos and extracting frames to PNG
 * - Drawing and editing bounding box annotations
 * - Tracking objects across frames using OpenCV CSRT tracker
 * - Managing object classes/categories
 * - Exporting annotations in YOLO, CVAT, and MOT formats
 */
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
    // Video/frame management
    void extractFrames(const QString &videoPath);  // Extract video to PNG frames
    void loadFrameList(const QString &directory);  // Load existing frames from directory
    void displayFrame(int index);                  // Display frame and its annotations
    void updateNavigationState();                  // Update button enabled states
    void preloadFrames(int centerIndex);           // Preload nearby frames into cache
    QPixmap* getFrame(int index);                  // Get frame from cache or load it
    cv::Mat loadCvImage(int index);                // Load frame as OpenCV Mat

    // Annotation persistence
    void loadAnnotations();                        // Load YOLO annotations from .txt files
    void loadClasses();                            // Load class names from classes.txt
    void saveClasses();                            // Save class names to classes.txt
    QString rectToYolo(const QRect &rect, int classId, int imageWidth, int imageHeight);

    // Object tracking
    void trackToFrame(int targetIndex);            // Track current object to target frame
    void updateObjectList();                       // Refresh object list widget
    QColor getColorForObject(int objectId);        // Get unique color for object
    int getNextObjectId();                         // Generate next available object ID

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

    // Frame data
    QStringList m_framePaths;              // Paths to all PNG frames
    int m_currentFrame;                    // Currently displayed frame index
    QString m_outputDir;                   // Directory containing frames
    QRect m_selectedRect;                  // Current selection rectangle

    // Frame caching for smooth navigation
    QCache<int, QPixmap> m_frameCache;
    static const int CACHE_SIZE = 50;

    // Multi-object annotation data
    QMap<int, TrackedObject> m_objects;    // All tracked objects (id -> object)
    int m_currentObjectId;                 // Currently selected object (-1 if none)
    QStringList m_classNames;              // Available class/category names

    // OpenCV tracker state
    cv::Ptr<cv::Tracker> m_tracker;        // CSRT tracker instance
    bool m_isTracking;                     // Whether tracking mode is active
    int m_trackStartFrame;                 // Frame where tracking started

    // Playback state
    QTimer *m_playTimer;
    bool m_isPlaying;
};

#endif // MAINWINDOW_H
