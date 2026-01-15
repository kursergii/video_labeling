# Multi-Object Video Tracker

A Qt6/OpenCV-based application for video annotation and multi-object tracking with export support for various annotation formats.

## Features

### Video Processing
- Open video files (MP4, AVI, MKV, MOV, WMV, FLV)
- Automatic frame extraction to PNG with caching
- Smart loading - reuses existing extracted frames if available
- Frame-by-frame navigation with slider and prev/next buttons
- Video playback with adjustable FPS (1-60)

### Multi-Object Annotation
- Draw bounding boxes by clicking and dragging on frames
- Support for multiple tracked objects with unique IDs
- Color-coded visualization for each object
- Object labels displayed on frames (ID:class format)
- Add/delete objects dynamically
- Per-frame annotation storage

### Object Tracking
- CSRT tracker (OpenCV) for automatic object tracking
- Track objects across frames with single-click progression
- Re-draw capability when tracker loses accuracy
- Tracking state preserved during playback

### Category/Class Management
- Default classes: object, person, car, animal
- Add custom classes via UI
- Assign classes to each tracked object
- Classes saved to `classes.txt` for reuse

### Export Formats
- **YOLO** - Normalized coordinates (class, x_center, y_center, width, height)
- **CVAT** - XML format compatible with CVAT annotation tool
- **MOT** - MOTChallenge format (frame, id, x, y, w, h, conf, class, visibility)
- **Video** - Generate annotated video with colored bounding boxes

## Requirements

- Qt 6.x (Widgets module)
- OpenCV 4.x (core, imgcodecs, videoio, tracking)
- CMake 3.16+
- C++17 compiler

## Building

```bash
mkdir build && cd build
cmake ..
make  # or ninja
```

## Usage

1. Click **Open Video** to select a video file
2. Frames are extracted to a folder named after the video
3. Use **Add** to create a new tracked object
4. Draw bounding box on the object in the frame
5. Select class from dropdown or add new class with **+**
6. Use **Track** to enable automatic tracking, then **>** to track to next frame
7. Navigate frames with slider or prev/next buttons
8. Export annotations in desired format

### Keyboard/Mouse Controls
- **Left click + drag** - Draw bounding box
- **< / >** buttons - Previous/next frame
- **Slider** - Jump to specific frame

### Object List
- Click object in list to select it
- Selected object shown with thicker border
- Change class via dropdown when object is selected

## File Structure

```
video_name/
├── frame_000000.png
├── frame_000001.png
├── ...
├── frame_000000.txt  (YOLO annotations)
├── frame_000001.txt
├── ...
└── classes.txt
```

## Export Format Details

### YOLO Format
Each `.txt` file contains one line per object:
```
<class_id> <x_center> <y_center> <width> <height>
```
All values normalized to [0, 1].

### CVAT XML Format
```xml
<annotations>
  <track id="1" label="person">
    <box frame="0" xtl="100" ytl="200" xbr="300" ybr="400" .../>
  </track>
</annotations>
```

### MOT Format
CSV with columns:
```
frame, id, x, y, width, height, confidence, class, visibility
```
Frame numbers are 1-indexed.

## License

MIT License
