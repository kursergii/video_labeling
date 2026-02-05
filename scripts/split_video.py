#!/usr/bin/env python3
"""
Split long video into 10-second segments.

Usage:
    ./split_video.py video.avi              # Creates folder "video/" with video1.avi, video2.avi, ...
    ./split_video.py video.mp4 -d 15        # 15-second segments
    ./split_video.py video.mp4 -o output/   # Custom output folder
"""

import argparse
import subprocess
import sys
from pathlib import Path


def get_video_duration(video_path: str) -> float:
    """Get video duration in seconds using ffprobe."""
    cmd = [
        "ffprobe", "-v", "error",
        "-show_entries", "format=duration",
        "-of", "default=noprint_wrappers=1:nokey=1",
        video_path
    ]
    try:
        result = subprocess.run(cmd, capture_output=True, text=True, check=True)
        return float(result.stdout.strip())
    except (subprocess.CalledProcessError, ValueError) as e:
        print(f"Error getting video duration: {e}")
        sys.exit(1)


def split_video(video_path: str, segment_duration: int = 10, output_dir: str = None):
    """Split video into segments of specified duration."""
    video = Path(video_path)

    if not video.exists():
        print(f"Error: Video file not found: {video_path}")
        sys.exit(1)

    # Output folder: use video name (without extension) if not specified
    if output_dir:
        out_folder = Path(output_dir)
    else:
        out_folder = video.parent / video.stem

    out_folder.mkdir(parents=True, exist_ok=True)

    # Get video duration
    duration = get_video_duration(video_path)
    num_segments = int(duration // segment_duration) + (1 if duration % segment_duration > 0 else 0)

    print(f"Video: {video.name}")
    print(f"Duration: {duration:.1f}s")
    print(f"Segment duration: {segment_duration}s")
    print(f"Output folder: {out_folder}")
    print(f"Segments to create: {num_segments}")
    print()

    # Split video using ffmpeg
    for i in range(num_segments):
        start_time = i * segment_duration
        output_file = out_folder / f"{video.stem}{i + 1}{video.suffix}"

        cmd = [
            "ffmpeg", "-y",
            "-i", str(video),
            "-ss", str(start_time),
            "-t", str(segment_duration),
            "-c", "copy",  # No re-encoding (fast)
            str(output_file)
        ]

        print(f"Creating {output_file.name}... ", end="", flush=True)

        try:
            subprocess.run(cmd, capture_output=True, check=True)
            print("done")
        except subprocess.CalledProcessError as e:
            print(f"error: {e.stderr.decode()}")
            continue

    print(f"\nSplit complete! {num_segments} segments in {out_folder}/")


def main():
    parser = argparse.ArgumentParser(
        description="Split long video into segments",
        formatter_class=argparse.RawDescriptionHelpFormatter,
        epilog="""
Examples:
    ./split_video.py video.avi              # 10-second segments
    ./split_video.py video.mp4 -d 15        # 15-second segments
    ./split_video.py video.mp4 -o clips/    # Custom output folder
        """
    )
    parser.add_argument("video", help="Input video file")
    parser.add_argument("-d", "--duration", type=int, default=10,
                        help="Segment duration in seconds (default: 10)")
    parser.add_argument("-o", "--output", help="Output folder (default: video filename)")

    args = parser.parse_args()

    # Check ffmpeg is installed
    try:
        subprocess.run(["ffmpeg", "-version"], capture_output=True, check=True)
    except FileNotFoundError:
        print("Error: ffmpeg not found. Install it with:")
        print("  macOS:  brew install ffmpeg")
        print("  Ubuntu: sudo apt install ffmpeg")
        sys.exit(1)

    split_video(args.video, args.duration, args.output)


if __name__ == "__main__":
    main()
