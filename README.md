# Labeling

A Qt6/OpenCV-based application for video and image annotation with YOLO export support.

## Features

### Input Sources
- **Video files** - MP4, AVI, MKV, MOV, WMV, FLV (auto-extracts frames)
- **Image folders** - PNG, JPG, JPEG, BMP, TIFF

### Annotation
- Draw bounding boxes by clicking and dragging
- Multiple objects with unique IDs and colors
- Custom class/category management
- Per-frame annotation storage

### Object Tracking (for video)
- CSRT tracker (OpenCV) for automatic tracking across frames
- Re-draw capability when tracker loses accuracy

### Export
- **YOLO format** - Normalized coordinates for training
- **Annotated video** - MP4 with colored bounding boxes

## Requirements

- Qt 6.x (Widgets module)
- OpenCV 4.x (core, imgcodecs, videoio, tracking)
- CMake 3.16+
- C++17 compiler

## Building

```bash
mkdir build && cd build
cmake ..
make
```

Executable is built to `bin/labeling`.

## Workflow

### 1. Open Source

- **Open Video**: Select video file, frames are extracted automatically
- **Open Images**: Select folder with images

### 2. Add Objects

1. Click **Add** to create a new object
2. Draw bounding box around the object
3. Select or add class with **+** button

### 3. Track Objects (video only)

1. Click **Track** to enable automatic tracking
2. Use **>** to track object to next frame
3. Redraw if tracker loses accuracy

### 4. Navigate

- **< / >** buttons: Previous/next frame
- **Slider**: Jump to specific frame
- **Play/Stop**: Video playback with adjustable FPS

### 5. Export

- **Save YOLO**: Export annotations as .txt files
- **Save Video**: Generate video with drawn boxes

## Controls Reference

| Action | How To |
|--------|--------|
| Draw box | Left click + drag on frame |
| Select object | Click object in list |
| Change class | Select object, use class dropdown |
| Delete object | Select object, click Delete |
| Clear box | Select object, click Clear |

## Output Structure

```
video_name/           # or image folder
├── image_001.png
├── image_001.txt     # YOLO annotation
├── image_002.png
├── image_002.txt
├── ...
└── classes.txt       # Class names
```

## YOLO Annotation Format

Each `.txt` file contains one line per object:

```
<class_id> <x_center> <y_center> <width> <height>
```

All values normalized to [0, 1]:
- `x_center`: Box center X / image width
- `y_center`: Box center Y / image height
- `width`: Box width / image width
- `height`: Box height / image height

Example: `0 0.5 0.5 0.2 0.3` = Class 0, centered, 20% width, 30% height

## Tips for Good Labels

### Bounding Boxes
- Draw tight boxes around objects
- Include full object, no parts cut off
- Be consistent across frames

### Tracking
- Label every N frames (e.g., every 5th frame)
- Use tracker to interpolate, then verify
- Redraw when object changes significantly

### Classes
- Add classes before labeling (saves time)
- Use consistent naming

## Scripts

### split_video.py

Split long videos into shorter segments for easier labeling. Requires `ffmpeg`.

```bash
./scripts/split_video.py video.avi              # 10-second segments
./scripts/split_video.py video.mp4 -d 15        # 15-second segments
./scripts/split_video.py video.mp4 -o output/   # Custom output folder
```

## Project Structure

```
labeling/
├── CMakeLists.txt
├── src/
│   ├── main.cpp
│   ├── mainwindow.cpp
│   ├── mainwindow.h
│   ├── imagelabel.cpp
│   └── imagelabel.h
├── scripts/
│   └── split_video.py
├── bin/              # Built executable
└── build/            # Build files
```

## License

MIT License
