#include "mainwindow.h"
#include "imagelabel.h"

#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QFileDialog>
#include <QFileInfo>
#include <QDir>
#include <QMessageBox>
#include <QApplication>
#include <QPixmap>
#include <QFile>
#include <QTextStream>
#include <QInputDialog>
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonArray>
#include <QGroupBox>
#include <QSplitter>

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
    , m_currentFrame(0)
    , m_frameCache(CACHE_SIZE)
    , m_currentObjectId(-1)
    , m_isTracking(false)
    , m_trackStartFrame(-1)
    , m_isPlaying(false)
{
    m_playTimer = new QTimer(this);
    connect(m_playTimer, &QTimer::timeout, this, &MainWindow::onPlayTimer);

    // Default classes
    m_classNames << "object" << "person" << "car" << "animal";

    setWindowTitle("Multi-Object Tracker");
    setMinimumSize(1000, 700);

    auto *centralWidget = new QWidget(this);
    auto *mainLayout = new QHBoxLayout(centralWidget);

    // Left panel - image and controls
    auto *leftPanel = new QWidget(this);
    auto *leftLayout = new QVBoxLayout(leftPanel);

    // Open button
    m_openButton = new QPushButton("Open Video", this);
    m_openButton->setMinimumHeight(40);

    // Image display area
    m_imageLabel = new ImageLabel(this);
    m_imageLabel->setMinimumSize(640, 480);
    m_imageLabel->setStyleSheet("QLabel { background-color: #2d2d2d; border: 1px solid #555; }");

    // Selection info
    auto *selectionLayout = new QHBoxLayout();
    m_selectionLabel = new QLabel("Selection: None", this);
    m_clearSelectionButton = new QPushButton("Clear", this);
    m_clearSelectionButton->setEnabled(false);
    selectionLayout->addWidget(m_selectionLabel);
    selectionLayout->addStretch();
    selectionLayout->addWidget(m_clearSelectionButton);

    // Tracking controls
    auto *trackingLayout = new QHBoxLayout();
    m_trackButton = new QPushButton("Track", this);
    m_trackButton->setEnabled(false);
    m_stopTrackButton = new QPushButton("Stop Track", this);
    m_stopTrackButton->setEnabled(false);
    trackingLayout->addWidget(m_trackButton);
    trackingLayout->addWidget(m_stopTrackButton);
    trackingLayout->addStretch();

    // Playback controls
    auto *playbackLayout = new QHBoxLayout();
    m_playButton = new QPushButton("Play", this);
    m_playButton->setEnabled(false);
    m_stopPlayButton = new QPushButton("Stop", this);
    m_stopPlayButton->setEnabled(false);
    m_fpsSpinBox = new QSpinBox(this);
    m_fpsSpinBox->setRange(1, 60);
    m_fpsSpinBox->setValue(10);
    m_fpsSpinBox->setSuffix(" fps");
    playbackLayout->addWidget(m_playButton);
    playbackLayout->addWidget(m_stopPlayButton);
    playbackLayout->addWidget(m_fpsSpinBox);
    playbackLayout->addStretch();

    // Navigation controls
    auto *navLayout = new QHBoxLayout();
    m_prevButton = new QPushButton("<", this);
    m_prevButton->setFixedWidth(50);
    m_prevButton->setEnabled(false);
    m_nextButton = new QPushButton(">", this);
    m_nextButton->setFixedWidth(50);
    m_nextButton->setEnabled(false);
    m_frameSlider = new QSlider(Qt::Horizontal, this);
    m_frameSlider->setEnabled(false);
    m_frameCountLabel = new QLabel("0 / 0", this);
    m_frameCountLabel->setFixedWidth(100);
    m_frameCountLabel->setAlignment(Qt::AlignCenter);
    navLayout->addWidget(m_prevButton);
    navLayout->addWidget(m_frameSlider);
    navLayout->addWidget(m_nextButton);
    navLayout->addWidget(m_frameCountLabel);

    // Status
    m_statusLabel = new QLabel("Open a video file to start", this);
    m_statusLabel->setAlignment(Qt::AlignCenter);
    m_progressBar = new QProgressBar(this);
    m_progressBar->setVisible(false);

    leftLayout->addWidget(m_openButton);
    leftLayout->addWidget(m_imageLabel, 1);
    leftLayout->addLayout(selectionLayout);
    leftLayout->addLayout(trackingLayout);
    leftLayout->addLayout(playbackLayout);
    leftLayout->addLayout(navLayout);
    leftLayout->addWidget(m_statusLabel);
    leftLayout->addWidget(m_progressBar);

    // Right panel - objects and export
    auto *rightPanel = new QWidget(this);
    rightPanel->setFixedWidth(250);
    auto *rightLayout = new QVBoxLayout(rightPanel);

    // Objects group
    auto *objectsGroup = new QGroupBox("Objects", this);
    auto *objectsLayout = new QVBoxLayout(objectsGroup);

    m_objectList = new QListWidget(this);
    m_objectList->setMaximumHeight(150);

    auto *objectButtonsLayout = new QHBoxLayout();
    m_addObjectButton = new QPushButton("Add", this);
    m_deleteObjectButton = new QPushButton("Delete", this);
    m_deleteObjectButton->setEnabled(false);
    objectButtonsLayout->addWidget(m_addObjectButton);
    objectButtonsLayout->addWidget(m_deleteObjectButton);

    auto *classLayout = new QHBoxLayout();
    m_classComboBox = new QComboBox(this);
    m_classComboBox->addItems(m_classNames);
    m_addClassButton = new QPushButton("+", this);
    m_addClassButton->setFixedWidth(30);
    classLayout->addWidget(new QLabel("Class:", this));
    classLayout->addWidget(m_classComboBox, 1);
    classLayout->addWidget(m_addClassButton);

    objectsLayout->addWidget(m_objectList);
    objectsLayout->addLayout(objectButtonsLayout);
    objectsLayout->addLayout(classLayout);

    // Annotation count
    m_annotationCountLabel = new QLabel("Total annotations: 0", this);

    // Export group
    auto *exportGroup = new QGroupBox("Export", this);
    auto *exportLayout = new QVBoxLayout(exportGroup);

    m_saveAnnotationsButton = new QPushButton("Save YOLO", this);
    m_saveAnnotationsButton->setEnabled(false);
    m_exportCVATButton = new QPushButton("Export CVAT", this);
    m_exportCVATButton->setEnabled(false);
    m_exportMOTButton = new QPushButton("Export MOT", this);
    m_exportMOTButton->setEnabled(false);
    m_makeVideoButton = new QPushButton("Make Video", this);
    m_makeVideoButton->setEnabled(false);

    exportLayout->addWidget(m_saveAnnotationsButton);
    exportLayout->addWidget(m_exportCVATButton);
    exportLayout->addWidget(m_exportMOTButton);
    exportLayout->addWidget(m_makeVideoButton);

    rightLayout->addWidget(objectsGroup);
    rightLayout->addWidget(m_annotationCountLabel);
    rightLayout->addWidget(exportGroup);
    rightLayout->addStretch();

    mainLayout->addWidget(leftPanel, 1);
    mainLayout->addWidget(rightPanel);

    setCentralWidget(centralWidget);

    // Connect signals
    connect(m_openButton, &QPushButton::clicked, this, &MainWindow::openVideo);
    connect(m_prevButton, &QPushButton::clicked, this, &MainWindow::previousFrame);
    connect(m_nextButton, &QPushButton::clicked, this, &MainWindow::nextFrame);
    connect(m_frameSlider, &QSlider::valueChanged, this, &MainWindow::sliderChanged);
    connect(m_imageLabel, &ImageLabel::selectionChanged, this, &MainWindow::onSelectionChanged);
    connect(m_imageLabel, &ImageLabel::selectionFinished, this, &MainWindow::onSelectionFinished);
    connect(m_clearSelectionButton, &QPushButton::clicked, this, &MainWindow::clearSelection);
    connect(m_saveAnnotationsButton, &QPushButton::clicked, this, &MainWindow::saveAnnotations);
    connect(m_trackButton, &QPushButton::clicked, this, &MainWindow::startTracking);
    connect(m_stopTrackButton, &QPushButton::clicked, this, &MainWindow::stopTracking);
    connect(m_playButton, &QPushButton::clicked, this, &MainWindow::playVideo);
    connect(m_stopPlayButton, &QPushButton::clicked, this, &MainWindow::stopVideo);
    connect(m_makeVideoButton, &QPushButton::clicked, this, &MainWindow::makeVideo);
    connect(m_addObjectButton, &QPushButton::clicked, this, &MainWindow::addObject);
    connect(m_deleteObjectButton, &QPushButton::clicked, this, &MainWindow::deleteObject);
    connect(m_objectList, &QListWidget::currentRowChanged, this, &MainWindow::onObjectSelected);
    connect(m_classComboBox, QOverload<int>::of(&QComboBox::currentIndexChanged), this, &MainWindow::onClassChanged);
    connect(m_addClassButton, &QPushButton::clicked, this, &MainWindow::addClass);
    connect(m_exportCVATButton, &QPushButton::clicked, this, &MainWindow::exportCVAT);
    connect(m_exportMOTButton, &QPushButton::clicked, this, &MainWindow::exportMOT);
}

void MainWindow::openVideo()
{
    QString videoPath = QFileDialog::getOpenFileName(
        this,
        "Open Video File",
        QString(),
        "Video Files (*.mp4 *.avi *.mkv *.mov *.wmv *.flv);;All Files (*)"
    );

    if (!videoPath.isEmpty()) {
        extractFrames(videoPath);
    }
}

/**
 * Extract frames from video file to PNG images.
 * If frames already exist in the output directory, load them instead.
 */
void MainWindow::extractFrames(const QString &videoPath)
{
    QFileInfo fileInfo(videoPath);
    QString baseName = fileInfo.completeBaseName();
    m_outputDir = fileInfo.absolutePath() + "/" + baseName;

    QDir dir(m_outputDir);

    // Check if frames were already extracted previously
    if (dir.exists()) {
        QStringList pngFiles = dir.entryList(QStringList() << "*.png", QDir::Files);
        if (!pngFiles.isEmpty()) {
            m_statusLabel->setText(QString("Loaded %1 existing frames").arg(pngFiles.size()));
            loadFrameList(m_outputDir);
            return;
        }
    }

    if (!dir.exists()) {
        if (!dir.mkpath(m_outputDir)) {
            QMessageBox::critical(this, "Error", "Failed to create output directory");
            return;
        }
    }

    cv::VideoCapture video(videoPath.toStdString());
    if (!video.isOpened()) {
        QMessageBox::critical(this, "Error", "Failed to open video file");
        return;
    }

    int totalFrames = static_cast<int>(video.get(cv::CAP_PROP_FRAME_COUNT));
    m_progressBar->setRange(0, totalFrames);
    m_progressBar->setValue(0);
    m_progressBar->setVisible(true);
    m_openButton->setEnabled(false);

    cv::Mat frame;
    int frameNumber = 0;

    while (video.read(frame)) {
        QString framePath = QString("%1/frame_%2.png")
            .arg(m_outputDir)
            .arg(frameNumber, 6, 10, QChar('0'));
        cv::imwrite(framePath.toStdString(), frame);
        frameNumber++;
        m_progressBar->setValue(frameNumber);
        m_statusLabel->setText(QString("Extracting frame %1 of %2").arg(frameNumber).arg(totalFrames));
        QApplication::processEvents();
    }

    video.release();
    m_progressBar->setVisible(false);
    m_openButton->setEnabled(true);
    m_statusLabel->setText(QString("Extracted %1 frames").arg(frameNumber));
    loadFrameList(m_outputDir);
}

void MainWindow::loadFrameList(const QString &directory)
{
    QDir dir(directory);
    QStringList filters;
    filters << "*.png";

    m_framePaths.clear();
    m_objects.clear();
    m_currentObjectId = -1;

    QStringList files = dir.entryList(filters, QDir::Files, QDir::Name);
    for (const QString &file : files) {
        m_framePaths.append(dir.absoluteFilePath(file));
    }

    if (m_framePaths.isEmpty()) {
        m_statusLabel->setText("No frames found");
        return;
    }

    m_currentFrame = 0;
    m_frameSlider->setRange(0, m_framePaths.size() - 1);
    m_frameSlider->setValue(0);
    m_frameSlider->setEnabled(true);

    m_frameCache.clear();
    preloadFrames(0);

    loadAnnotations();
    loadClasses();

    m_isTracking = false;
    m_tracker.release();

    updateObjectList();
    updateNavigationState();
    displayFrame(0);
}

/**
 * Get a unique color for an object based on its ID.
 * Colors cycle through a predefined palette for visual distinction.
 */
QColor MainWindow::getColorForObject(int objectId)
{
    static QVector<QColor> colors = {
        QColor(255, 0, 0),     // Red
        QColor(0, 255, 0),     // Green
        QColor(0, 0, 255),     // Blue
        QColor(255, 255, 0),   // Yellow
        QColor(255, 0, 255),   // Magenta
        QColor(0, 255, 255),   // Cyan
        QColor(255, 128, 0),   // Orange
        QColor(128, 0, 255),   // Purple
        QColor(0, 255, 128),   // Spring green
        QColor(255, 0, 128),   // Rose
    };
    return colors[objectId % colors.size()];
}

int MainWindow::getNextObjectId()
{
    int maxId = 0;
    for (auto it = m_objects.constBegin(); it != m_objects.constEnd(); ++it) {
        if (it.key() > maxId) maxId = it.key();
    }
    return maxId + 1;
}

void MainWindow::updateObjectList()
{
    m_objectList->blockSignals(true);
    m_objectList->clear();

    for (auto it = m_objects.constBegin(); it != m_objects.constEnd(); ++it) {
        const TrackedObject &obj = it.value();
        QString className = (obj.classId < m_classNames.size()) ? m_classNames[obj.classId] : "unknown";
        QString text = QString("ID %1: %2 (%3 frames)")
            .arg(obj.id)
            .arg(className)
            .arg(obj.frames.size());

        QListWidgetItem *item = new QListWidgetItem(text);
        item->setData(Qt::UserRole, obj.id);
        item->setForeground(getColorForObject(obj.id));
        m_objectList->addItem(item);
    }

    // Restore selection
    for (int i = 0; i < m_objectList->count(); ++i) {
        if (m_objectList->item(i)->data(Qt::UserRole).toInt() == m_currentObjectId) {
            m_objectList->setCurrentRow(i);
            break;
        }
    }

    m_objectList->blockSignals(false);

    // Update annotation count
    int totalAnnotations = 0;
    for (const TrackedObject &obj : m_objects) {
        totalAnnotations += obj.frames.size();
    }
    m_annotationCountLabel->setText(QString("Total annotations: %1").arg(totalAnnotations));
}

void MainWindow::displayFrame(int index)
{
    if (index < 0 || index >= m_framePaths.size()) {
        return;
    }

    m_currentFrame = index;

    QPixmap *pixmap = getFrame(index);
    if (!pixmap) {
        return;
    }

    m_imageLabel->setImage(*pixmap);

    // Build display rectangles for all objects
    QVector<DisplayRect> rects;
    for (auto it = m_objects.constBegin(); it != m_objects.constEnd(); ++it) {
        const TrackedObject &obj = it.value();
        if (obj.frames.contains(index)) {
            DisplayRect dr;
            dr.rect = obj.frames[index];
            dr.color = getColorForObject(obj.id);
            QString className = (obj.classId < m_classNames.size()) ? m_classNames[obj.classId] : "?";
            dr.label = QString("%1:%2").arg(obj.id).arg(className);
            dr.isActive = (obj.id == m_currentObjectId);
            rects.append(dr);
        }
    }
    m_imageLabel->setRectangles(rects);

    // Show selection for current object if it exists on this frame
    if (m_currentObjectId >= 0 && m_objects.contains(m_currentObjectId)) {
        const TrackedObject &obj = m_objects[m_currentObjectId];
        if (obj.frames.contains(index)) {
            m_imageLabel->setSelection(obj.frames[index]);
            QRect rect = obj.frames[index];
            m_selectionLabel->setText(QString("Object %1: x=%2, y=%3, w=%4, h=%5")
                .arg(m_currentObjectId).arg(rect.x()).arg(rect.y()).arg(rect.width()).arg(rect.height()));
            m_clearSelectionButton->setEnabled(true);
        } else {
            m_imageLabel->clearSelection();
            m_selectionLabel->setText(QString("Object %1: No annotation on this frame").arg(m_currentObjectId));
            m_clearSelectionButton->setEnabled(false);
        }
    } else {
        m_imageLabel->clearSelection();
        m_selectionLabel->setText("No object selected");
        m_clearSelectionButton->setEnabled(false);
    }

    m_frameCountLabel->setText(QString("%1 / %2").arg(index + 1).arg(m_framePaths.size()));

    m_frameSlider->blockSignals(true);
    m_frameSlider->setValue(index);
    m_frameSlider->blockSignals(false);

    updateNavigationState();
    preloadFrames(index);
}

QPixmap* MainWindow::getFrame(int index)
{
    if (index < 0 || index >= m_framePaths.size()) {
        return nullptr;
    }

    if (m_frameCache.contains(index)) {
        return m_frameCache[index];
    }

    QPixmap *pixmap = new QPixmap(m_framePaths[index]);
    if (pixmap->isNull()) {
        delete pixmap;
        return nullptr;
    }

    m_frameCache.insert(index, pixmap);
    return pixmap;
}

cv::Mat MainWindow::loadCvImage(int index)
{
    if (index < 0 || index >= m_framePaths.size()) {
        return cv::Mat();
    }
    return cv::imread(m_framePaths[index].toStdString());
}

void MainWindow::preloadFrames(int centerIndex)
{
    const int preloadRadius = 10;
    int start = qMax(0, centerIndex - preloadRadius);
    int end = qMin(m_framePaths.size() - 1, centerIndex + preloadRadius);

    for (int i = start; i <= end; ++i) {
        if (!m_frameCache.contains(i)) {
            QPixmap *pixmap = new QPixmap(m_framePaths[i]);
            if (!pixmap->isNull()) {
                m_frameCache.insert(i, pixmap);
            } else {
                delete pixmap;
            }
        }
    }
}

void MainWindow::updateNavigationState()
{
    m_prevButton->setEnabled(m_currentFrame > 0 && !m_isPlaying);
    m_nextButton->setEnabled(m_currentFrame < m_framePaths.size() - 1);

    bool hasObjects = !m_objects.isEmpty();
    bool hasCurrentObject = m_currentObjectId >= 0 && m_objects.contains(m_currentObjectId);
    bool hasCurrentSelection = hasCurrentObject && m_objects[m_currentObjectId].frames.contains(m_currentFrame);

    m_trackButton->setEnabled(hasCurrentSelection && m_currentFrame < m_framePaths.size() - 1 && !m_isPlaying);
    m_stopTrackButton->setEnabled(m_isTracking && !m_isPlaying);

    m_playButton->setEnabled(!m_framePaths.isEmpty() && m_currentFrame < m_framePaths.size() - 1 && !m_isPlaying);
    m_stopPlayButton->setEnabled(m_isPlaying);

    m_deleteObjectButton->setEnabled(hasCurrentObject);

    m_saveAnnotationsButton->setEnabled(hasObjects && !m_isPlaying);
    m_exportCVATButton->setEnabled(hasObjects && !m_isPlaying);
    m_exportMOTButton->setEnabled(hasObjects && !m_isPlaying);
    m_makeVideoButton->setEnabled(hasObjects && !m_isPlaying);
}

void MainWindow::previousFrame()
{
    if (m_currentFrame > 0) {
        displayFrame(m_currentFrame - 1);
    }
}

void MainWindow::nextFrame()
{
    if (m_isTracking && m_currentFrame < m_framePaths.size() - 1) {
        trackToFrame(m_currentFrame + 1);
    } else if (m_currentFrame < m_framePaths.size() - 1) {
        displayFrame(m_currentFrame + 1);
    }
}

void MainWindow::sliderChanged(int value)
{
    if (m_isTracking) {
        stopTracking();
    }
    displayFrame(value);
}

void MainWindow::onSelectionChanged(const QRect &rect)
{
    m_selectionLabel->setText(QString("Selection: x=%1, y=%2, w=%3, h=%4")
        .arg(rect.x()).arg(rect.y()).arg(rect.width()).arg(rect.height()));
}

void MainWindow::onSelectionFinished(const QRect &rect)
{
    if (m_currentObjectId < 0) {
        // Auto-create object if none selected
        addObject();
    }

    if (m_currentObjectId >= 0 && m_objects.contains(m_currentObjectId)) {
        m_objects[m_currentObjectId].frames[m_currentFrame] = rect;

        if (m_isTracking) {
            cv::Mat frame = loadCvImage(m_currentFrame);
            if (!frame.empty()) {
                m_tracker = cv::TrackerCSRT::create();
                cv::Rect bbox(rect.x(), rect.y(), rect.width(), rect.height());
                m_tracker->init(frame, bbox);
                m_trackStartFrame = m_currentFrame;
                m_statusLabel->setText("Tracker reinitialized");
            }
        }

        updateObjectList();
        updateNavigationState();
        displayFrame(m_currentFrame);
        m_statusLabel->setText(QString("Annotation saved for object %1, frame %2").arg(m_currentObjectId).arg(m_currentFrame + 1));
    }
}

void MainWindow::clearSelection()
{
    if (m_currentObjectId >= 0 && m_objects.contains(m_currentObjectId)) {
        m_objects[m_currentObjectId].frames.remove(m_currentFrame);
        updateObjectList();
        displayFrame(m_currentFrame);
    }
}

void MainWindow::addObject()
{
    int newId = getNextObjectId();
    TrackedObject obj;
    obj.id = newId;
    obj.classId = m_classComboBox->currentIndex();
    m_objects[newId] = obj;
    m_currentObjectId = newId;

    updateObjectList();
    updateNavigationState();
    displayFrame(m_currentFrame);

    m_statusLabel->setText(QString("Created object %1").arg(newId));
}

void MainWindow::deleteObject()
{
    if (m_currentObjectId >= 0 && m_objects.contains(m_currentObjectId)) {
        m_objects.remove(m_currentObjectId);
        m_currentObjectId = m_objects.isEmpty() ? -1 : m_objects.firstKey();

        updateObjectList();
        updateNavigationState();
        displayFrame(m_currentFrame);
    }
}

void MainWindow::onObjectSelected(int index)
{
    if (index >= 0 && index < m_objectList->count()) {
        m_currentObjectId = m_objectList->item(index)->data(Qt::UserRole).toInt();

        if (m_objects.contains(m_currentObjectId)) {
            m_classComboBox->blockSignals(true);
            m_classComboBox->setCurrentIndex(m_objects[m_currentObjectId].classId);
            m_classComboBox->blockSignals(false);
        }

        if (m_isTracking) {
            stopTracking();
        }

        displayFrame(m_currentFrame);
    }
}

void MainWindow::onClassChanged(int index)
{
    if (m_currentObjectId >= 0 && m_objects.contains(m_currentObjectId)) {
        m_objects[m_currentObjectId].classId = index;
        updateObjectList();
    }
}

void MainWindow::addClass()
{
    QString name = QInputDialog::getText(this, "Add Class", "Class name:");
    if (!name.isEmpty() && !m_classNames.contains(name)) {
        m_classNames.append(name);
        m_classComboBox->addItem(name);
        saveClasses();
    }
}

void MainWindow::startTracking()
{
    if (m_currentObjectId < 0 || !m_objects.contains(m_currentObjectId)) {
        return;
    }

    const TrackedObject &obj = m_objects[m_currentObjectId];
    if (!obj.frames.contains(m_currentFrame)) {
        QMessageBox::warning(this, "Warning", "No annotation on current frame for this object");
        return;
    }

    QRect rect = obj.frames[m_currentFrame];
    cv::Mat frame = loadCvImage(m_currentFrame);
    if (frame.empty()) {
        return;
    }

    m_tracker = cv::TrackerCSRT::create();
    cv::Rect bbox(rect.x(), rect.y(), rect.width(), rect.height());
    m_tracker->init(frame, bbox);

    m_isTracking = true;
    m_trackStartFrame = m_currentFrame;

    updateNavigationState();
    m_statusLabel->setText(QString("Tracking object %1 - use > to track next frame").arg(m_currentObjectId));
}

void MainWindow::stopTracking()
{
    m_isTracking = false;
    m_tracker.release();
    m_trackStartFrame = -1;

    updateNavigationState();
    m_statusLabel->setText("Tracking stopped");
}

/**
 * Use OpenCV tracker to track current object to target frame.
 * If tracking fails (object lost or invalid bbox), user can redraw.
 */
void MainWindow::trackToFrame(int targetIndex)
{
    if (!m_isTracking || !m_tracker || m_currentObjectId < 0) {
        displayFrame(targetIndex);
        return;
    }

    cv::Mat frame = loadCvImage(targetIndex);
    if (frame.empty()) {
        return;
    }

    cv::Rect bbox;
    bool success = m_tracker->update(frame, bbox);

    // Validate tracking result: must be within frame bounds and reasonable size
    if (success && bbox.x >= 0 && bbox.y >= 0 &&
        bbox.x + bbox.width < frame.cols && bbox.y + bbox.height < frame.rows &&
        bbox.width > 5 && bbox.height > 5) {

        QRect newRect(bbox.x, bbox.y, bbox.width, bbox.height);
        m_objects[m_currentObjectId].frames[targetIndex] = newRect;
        m_currentFrame = targetIndex;

        updateObjectList();
        displayFrame(targetIndex);
        m_statusLabel->setText(QString("Tracked object %1 to frame %2").arg(m_currentObjectId).arg(targetIndex + 1));
    } else {
        // Tracking lost - user can redraw selection to reinitialize tracker
        m_statusLabel->setText("Tracking lost - redraw selection to continue");
        displayFrame(targetIndex);
    }
}

void MainWindow::playVideo()
{
    if (m_currentFrame >= m_framePaths.size() - 1) {
        return;
    }

    m_isPlaying = true;
    int interval = 1000 / m_fpsSpinBox->value();
    m_playTimer->start(interval);

    updateNavigationState();
    m_statusLabel->setText(QString("Playing at %1 fps").arg(m_fpsSpinBox->value()));
}

void MainWindow::stopVideo()
{
    m_isPlaying = false;
    m_playTimer->stop();

    updateNavigationState();
    m_statusLabel->setText("Playback stopped");
}

void MainWindow::onPlayTimer()
{
    if (m_currentFrame >= m_framePaths.size() - 1) {
        stopVideo();
        return;
    }

    if (m_isTracking) {
        trackToFrame(m_currentFrame + 1);
    } else {
        displayFrame(m_currentFrame + 1);
    }
}

/**
 * Convert bounding box to YOLO format: class_id x_center y_center width height
 * All coordinates are normalized to [0, 1] relative to image dimensions.
 */
QString MainWindow::rectToYolo(const QRect &rect, int classId, int imageWidth, int imageHeight)
{
    double xCenter = (rect.x() + rect.width() / 2.0) / imageWidth;
    double yCenter = (rect.y() + rect.height() / 2.0) / imageHeight;
    double width = static_cast<double>(rect.width()) / imageWidth;
    double height = static_cast<double>(rect.height()) / imageHeight;

    return QString("%1 %2 %3 %4 %5")
        .arg(classId)
        .arg(xCenter, 0, 'f', 6)
        .arg(yCenter, 0, 'f', 6)
        .arg(width, 0, 'f', 6)
        .arg(height, 0, 'f', 6);
}

void MainWindow::saveAnnotations()
{
    if (m_objects.isEmpty()) {
        return;
    }

    int savedCount = 0;

    for (int i = 0; i < m_framePaths.size(); ++i) {
        QStringList lines;

        for (const TrackedObject &obj : m_objects) {
            if (obj.frames.contains(i)) {
                QPixmap *pixmap = getFrame(i);
                if (pixmap) {
                    lines.append(rectToYolo(obj.frames[i], obj.classId, pixmap->width(), pixmap->height()));
                }
            }
        }

        QString txtPath = m_framePaths[i];
        txtPath.replace(".png", ".txt");

        if (!lines.isEmpty()) {
            QFile file(txtPath);
            if (file.open(QIODevice::WriteOnly | QIODevice::Text)) {
                QTextStream out(&file);
                for (const QString &line : lines) {
                    out << line << "\n";
                }
                file.close();
                savedCount++;
            }
        }
    }

    // Save classes.txt
    QString classesPath = m_outputDir + "/classes.txt";
    QFile classFile(classesPath);
    if (classFile.open(QIODevice::WriteOnly | QIODevice::Text)) {
        QTextStream out(&classFile);
        for (const QString &name : m_classNames) {
            out << name << "\n";
        }
        classFile.close();
    }

    m_statusLabel->setText(QString("Saved YOLO annotations for %1 frames").arg(savedCount));
    QMessageBox::information(this, "Saved", QString("Saved YOLO annotations for %1 frames").arg(savedCount));
}

/**
 * Export annotations in CVAT XML format.
 * CVAT uses track-based format with bounding boxes per frame.
 */
void MainWindow::exportCVAT()
{
    QString outputPath = QFileDialog::getSaveFileName(this, "Export CVAT", m_outputDir + "/annotations.xml", "XML Files (*.xml)");
    if (outputPath.isEmpty()) return;

    QFile file(outputPath);
    if (!file.open(QIODevice::WriteOnly | QIODevice::Text)) {
        QMessageBox::critical(this, "Error", "Failed to create file");
        return;
    }

    QTextStream out(&file);
    out << "<?xml version=\"1.0\" encoding=\"utf-8\"?>\n";
    out << "<annotations>\n";
    out << "  <version>1.1</version>\n";

    // Meta info
    out << "  <meta>\n";
    out << "    <task>\n";
    out << "      <size>" << m_framePaths.size() << "</size>\n";
    out << "      <labels>\n";
    for (int i = 0; i < m_classNames.size(); ++i) {
        out << "        <label>\n";
        out << "          <name>" << m_classNames[i] << "</name>\n";
        out << "        </label>\n";
    }
    out << "      </labels>\n";
    out << "    </task>\n";
    out << "  </meta>\n";

    // Tracks
    for (auto it = m_objects.constBegin(); it != m_objects.constEnd(); ++it) {
        const TrackedObject &obj = it.value();
        QString className = (obj.classId < m_classNames.size()) ? m_classNames[obj.classId] : "object";

        out << "  <track id=\"" << obj.id << "\" label=\"" << className << "\">\n";

        for (auto frameIt = obj.frames.constBegin(); frameIt != obj.frames.constEnd(); ++frameIt) {
            const QRect &rect = frameIt.value();
            out << "    <box frame=\"" << frameIt.key() << "\" "
                << "xtl=\"" << rect.x() << "\" ytl=\"" << rect.y() << "\" "
                << "xbr=\"" << rect.right() << "\" ybr=\"" << rect.bottom() << "\" "
                << "outside=\"0\" occluded=\"0\" keyframe=\"1\"/>\n";
        }

        out << "  </track>\n";
    }

    out << "</annotations>\n";
    file.close();

    m_statusLabel->setText("Exported CVAT format");
    QMessageBox::information(this, "Exported", "CVAT annotations exported to:\n" + outputPath);
}

/**
 * Export annotations in MOT Challenge format (CSV).
 * Format: frame, id, x, y, w, h, confidence, class, visibility
 * Frame numbers are 1-indexed as per MOT specification.
 */
void MainWindow::exportMOT()
{
    QString outputPath = QFileDialog::getSaveFileName(this, "Export MOT", m_outputDir + "/gt.txt", "Text Files (*.txt)");
    if (outputPath.isEmpty()) return;

    QFile file(outputPath);
    if (!file.open(QIODevice::WriteOnly | QIODevice::Text)) {
        QMessageBox::critical(this, "Error", "Failed to create file");
        return;
    }

    QTextStream out(&file);
    for (int frame = 0; frame < m_framePaths.size(); ++frame) {
        for (auto it = m_objects.constBegin(); it != m_objects.constEnd(); ++it) {
            const TrackedObject &obj = it.value();
            if (obj.frames.contains(frame)) {
                const QRect &rect = obj.frames[frame];
                // frame (1-indexed), id, x, y, w, h, conf, class, visibility
                out << (frame + 1) << "," << obj.id << ","
                    << rect.x() << "," << rect.y() << ","
                    << rect.width() << "," << rect.height() << ","
                    << "1," << (obj.classId + 1) << ",1\n";
            }
        }
    }

    file.close();

    m_statusLabel->setText("Exported MOT format");
    QMessageBox::information(this, "Exported", "MOT annotations exported to:\n" + outputPath);
}

/**
 * Generate output video with all annotations drawn as colored bounding boxes.
 * Each object is drawn with its unique color and label (ID:class).
 */
void MainWindow::makeVideo()
{
    if (m_objects.isEmpty()) {
        return;
    }

    QString outputPath = QFileDialog::getSaveFileName(this, "Save Video", m_outputDir + "/output.mp4", "Video Files (*.mp4 *.avi)");
    if (outputPath.isEmpty()) return;

    cv::Mat firstFrame = loadCvImage(0);
    if (firstFrame.empty()) {
        return;
    }

    int fps = m_fpsSpinBox->value();
    cv::VideoWriter writer(outputPath.toStdString(), cv::VideoWriter::fourcc('m', 'p', '4', 'v'), fps,
                           cv::Size(firstFrame.cols, firstFrame.rows));

    if (!writer.isOpened()) {
        QMessageBox::critical(this, "Error", "Failed to create video");
        return;
    }

    m_progressBar->setRange(0, m_framePaths.size());
    m_progressBar->setValue(0);
    m_progressBar->setVisible(true);

    for (int i = 0; i < m_framePaths.size(); ++i) {
        cv::Mat frame = loadCvImage(i);
        if (frame.empty()) continue;

        for (const TrackedObject &obj : m_objects) {
            if (obj.frames.contains(i)) {
                const QRect &rect = obj.frames[i];
                QColor color = getColorForObject(obj.id);
                cv::Scalar cvColor(color.blue(), color.green(), color.red());

                cv::rectangle(frame, cv::Point(rect.x(), rect.y()),
                              cv::Point(rect.right(), rect.bottom()), cvColor, 2);

                QString label = QString("%1:%2").arg(obj.id)
                    .arg(obj.classId < m_classNames.size() ? m_classNames[obj.classId] : "?");
                cv::putText(frame, label.toStdString(), cv::Point(rect.x(), rect.y() - 5),
                            cv::FONT_HERSHEY_SIMPLEX, 0.5, cvColor, 2);
            }
        }

        writer.write(frame);
        m_progressBar->setValue(i + 1);
        QApplication::processEvents();
    }

    writer.release();
    m_progressBar->setVisible(false);

    m_statusLabel->setText("Video saved");
    QMessageBox::information(this, "Complete", "Video saved to:\n" + outputPath);
}

/**
 * Load existing annotations from YOLO format .txt files.
 * Creates TrackedObject instances grouped by class when possible.
 */
void MainWindow::loadAnnotations()
{
    m_objects.clear();
    for (int i = 0; i < m_framePaths.size(); ++i) {
        QString txtPath = m_framePaths[i];
        txtPath.replace(".png", ".txt");

        QFile file(txtPath);
        if (file.open(QIODevice::ReadOnly | QIODevice::Text)) {
            QTextStream in(&file);
            while (!in.atEnd()) {
                QString line = in.readLine();
                QStringList parts = line.split(' ');
                if (parts.size() >= 5) {
                    int classId = parts[0].toInt();
                    QPixmap *pixmap = getFrame(i);
                    if (pixmap) {
                        int imgW = pixmap->width();
                        int imgH = pixmap->height();

                        double xCenter = parts[1].toDouble();
                        double yCenter = parts[2].toDouble();
                        double width = parts[3].toDouble();
                        double height = parts[4].toDouble();

                        int x = static_cast<int>((xCenter - width / 2.0) * imgW);
                        int y = static_cast<int>((yCenter - height / 2.0) * imgH);
                        int w = static_cast<int>(width * imgW);
                        int h = static_cast<int>(height * imgH);

                        // Create or find object with this class
                        int objId = -1;
                        for (auto it = m_objects.begin(); it != m_objects.end(); ++it) {
                            if (it->classId == classId && !it->frames.contains(i)) {
                                objId = it->id;
                                break;
                            }
                        }
                        if (objId < 0) {
                            objId = getNextObjectId();
                            TrackedObject obj;
                            obj.id = objId;
                            obj.classId = classId;
                            m_objects[objId] = obj;
                        }
                        m_objects[objId].frames[i] = QRect(x, y, w, h);
                    }
                }
            }
            file.close();
        }
    }

    if (!m_objects.isEmpty()) {
        m_currentObjectId = m_objects.firstKey();
        m_statusLabel->setText(QString("Loaded %1 objects").arg(m_objects.size()));
    }
}

void MainWindow::loadClasses()
{
    QString classesPath = m_outputDir + "/classes.txt";
    QFile file(classesPath);
    if (file.open(QIODevice::ReadOnly | QIODevice::Text)) {
        m_classNames.clear();
        QTextStream in(&file);
        while (!in.atEnd()) {
            QString line = in.readLine().trimmed();
            if (!line.isEmpty()) {
                m_classNames.append(line);
            }
        }
        file.close();

        m_classComboBox->clear();
        m_classComboBox->addItems(m_classNames);
    }
}

void MainWindow::saveClasses()
{
    QString classesPath = m_outputDir + "/classes.txt";
    QFile file(classesPath);
    if (file.open(QIODevice::WriteOnly | QIODevice::Text)) {
        QTextStream out(&file);
        for (const QString &name : m_classNames) {
            out << name << "\n";
        }
        file.close();
    }
}
