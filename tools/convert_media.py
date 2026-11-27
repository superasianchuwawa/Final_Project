import sys
import subprocess
import tempfile
from pathlib import Path

WIDTH = 160
HEIGHT = 120
FPS = 10
AUDIO_RATE = 8000

FRAME_BYTES = WIDTH * HEIGHT * 2
AUDIO_SAMPLES = AUDIO_RATE // FPS

if len(sys.argv) != 2:
    print("Usage: python convert_media.py input.mp4")
    sys.exit(1)

source = sys.argv[1]

with tempfile.TemporaryDirectory() as directory:
    video_path = Path(directory) / "video.raw"
    audio_path = Path(directory) / "audio.raw"

    subprocess.run([
        "ffmpeg", "-y",
        "-i", source,
        "-map", "0:v:0",
        "-vf",
        f"fps={FPS},scale={WIDTH}:{HEIGHT}:"
        "force_original_aspect_ratio=decrease,"
        f"pad={WIDTH}:{HEIGHT}:(ow-iw)/2:(oh-ih)/2",
        "-an",
        "-pix_fmt", "rgb565be",
        "-f", "rawvideo",
        str(video_path)
    ], check=True)

    subprocess.run([
        "ffmpeg", "-y",
        "-i", source,
        "-map", "0:a:0",
        "-vn",
        "-ac", "1",
        "-ar", str(AUDIO_RATE),
        "-f", "u8",
        str(audio_path)
    ], check=True)

    frames = 0

    with open(video_path, "rb") as video, \
         open(audio_path, "rb") as audio, \
         open("MEDIA.BIN", "wb") as output:

        while True:
            frame = video.read(FRAME_BYTES)

            if len(frame) != FRAME_BYTES:
                break

            samples = audio.read(AUDIO_SAMPLES)

            samples = samples.ljust(
                AUDIO_SAMPLES,
                b"\x80"
            )

            output.write(samples)
            output.write(frame)

            frames += 1

print(f"Frames: {frames}")
print(f"Duration: {frames / FPS:.2f} seconds")
print("Created MEDIA.BIN")