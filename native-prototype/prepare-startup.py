"""Decode owned startup movies into a codec-free local RGB/PCM playback cache.

Requires PyAV16.0.1 (FFmpeg), installed normally or under ignored deps/pyav.
The original AVI files are only read. Failed clips are reported, never replaced.
"""
import hashlib
import json
from pathlib import Path
import struct
import sys

ROOT = Path(__file__).resolve().parent
sys.path.insert(0, str(ROOT / "deps" / "pyav"))
import av


def prepare(name):
    source = ROOT.parent / "game" / "data" / "movies" / (name + ".avi")
    destination = ROOT / "bin" / "world-assets" / "startup" / (name + ".bin")
    destination.parent.mkdir(parents=True, exist_ok=True)
    pending = destination.with_suffix(".pending")
    audio = bytearray()
    frames = 0
    width = height = numerator = denominator = 0
    try:
        with av.open(str(source)) as container, pending.open("wb") as output:
            if len(container.streams.video) != 1 or len(container.streams.audio) != 1:
                raise ValueError("Expected one original video and one original audio stream")
            video = container.streams.video[0]
            width, height = video.width, video.height
            numerator, denominator = video.average_rate.numerator, video.average_rate.denominator
            if not (0 < width <= 640 and 0 < height <= 480 and 0 < numerator <= 120 and 0 < denominator <= 1000):
                raise ValueError("Unsupported original movie dimensions/rate")
            output.write(bytes(64))
            resampler = av.AudioResampler(format="s16", layout="stereo", rate=22050)
            for frame in container.decode():
                if isinstance(frame, av.VideoFrame):
                    if frame.width != width or frame.height != height:
                        raise ValueError("Original movie changes dimensions")
                    rgb = frame.reformat(format="rgb24")
                    plane = rgb.planes[0]
                    pixels = bytes(plane)
                    for row in range(height):
                        output.write(pixels[row * plane.line_size:row * plane.line_size + width * 3])
                    frames += 1
                elif isinstance(frame, av.AudioFrame):
                    for converted in resampler.resample(frame):
                        audio.extend(bytes(converted.planes[0])[:converted.samples * 4])
            for converted in resampler.resample(None):
                audio.extend(bytes(converted.planes[0])[:converted.samples * 4])
            if frames != video.frames or not audio:
                raise ValueError("Incomplete original movie decode")
            if abs(len(audio) / 88200 - frames * denominator / numerator) > .2:
                raise ValueError("Original audio/video duration mismatch")
            output.write(audio)
            output.seek(0)
            output.write(b"TNMV" + struct.pack("<15I", 1, width, height, numerator, denominator,
                                              frames, 22050, 2, len(audio), width * height * 3,
                                              0, 0, 0, 0, 0))
        pending.replace(destination)
        return {"name": name, "frames": frames, "width": width, "height": height,
                "rate": [numerator, denominator], "audioBytes": len(audio),
                "sourceSha256": hashlib.sha256(source.read_bytes()).hexdigest(),
                "cacheSha256": hashlib.sha256(destination.read_bytes()).hexdigest()}
    except Exception:
        pending.unlink(missing_ok=True)
        raise


if __name__ == "__main__":
    report = []
    for name in ["inter", "dmaman", "intro"]:
        try:
            report.append(prepare(name))
        except Exception as error:
            report.append({"name": name, "unavailable": type(error).__name__ + ": " + str(error)})
    evidence = ROOT / "world-research" / "startup-cache-preparation.json"
    evidence.parent.mkdir(parents=True, exist_ok=True)
    evidence.write_text(json.dumps({"pyav": av.__version__, "clips": report}, indent=2) + "\n")
    print(json.dumps(report))
    if not any("frames" in item for item in report):
        raise SystemExit("No original startup movies could be decoded")
