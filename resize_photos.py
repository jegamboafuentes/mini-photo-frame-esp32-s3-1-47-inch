#!/usr/bin/env python3
"""
Resize photos for Waveshare ESP32-S3-LCD-1.47 (172 x 320).

Usage:
  1. Drop images into the photos/ folder (jpg, jpeg, png, webp, heic, bmp)
  2. Run:  python3 resize_photos.py
  3. Copy everything from sd_ready/ to the root of your FAT32 SD card

Options:
  python3 resize_photos.py --fit     # letterbox (show full image, black bars)
  python3 resize_photos.py --cover   # fill screen, crop edges (default)
  python3 resize_photos.py --sync    # also copy sd_ready/ onto /Volumes/DISK_IMG if mounted
"""

from __future__ import annotations

import argparse
import shutil
import sys
from pathlib import Path

try:
    from PIL import Image, ImageOps
except ImportError:
    print("Pillow is required. Run:  python3 -m pip install Pillow")
    sys.exit(1)

# Display size for ESP32-S3-LCD-1.47
WIDTH = 172
HEIGHT = 320

ROOT = Path(__file__).resolve().parent
PHOTOS_DIR = ROOT / "photos"
OUT_DIR = ROOT / "sd_ready"
SD_VOLUME = Path("/Volumes/DISK_IMG")

SUPPORTED = {".jpg", ".jpeg", ".png", ".webp", ".bmp", ".tif", ".tiff", ".heic", ".heif"}


def prepare_image(src: Path, mode: str) -> Image.Image:
    img = Image.open(src)
    img = ImageOps.exif_transpose(img)  # honor phone orientation
    img = img.convert("RGB")

    if mode == "cover":
        # Scale to fill 172x320, then center-crop
        return ImageOps.fit(img, (WIDTH, HEIGHT), method=Image.Resampling.LANCZOS)
    else:
        # Fit inside 172x320 with black bars
        fitted = ImageOps.contain(img, (WIDTH, HEIGHT), method=Image.Resampling.LANCZOS)
        canvas = Image.new("RGB", (WIDTH, HEIGHT), (0, 0, 0))
        x = (WIDTH - fitted.width) // 2
        y = (HEIGHT - fitted.height) // 2
        canvas.paste(fitted, (x, y))
        return canvas


def process_all(mode: str) -> list[Path]:
    PHOTOS_DIR.mkdir(exist_ok=True)
    OUT_DIR.mkdir(exist_ok=True)

    # Clear previous outputs so deleted sources don't linger
    for old in OUT_DIR.glob("*.png"):
        old.unlink()

    sources = sorted(
        p for p in PHOTOS_DIR.iterdir()
        if p.is_file() and p.suffix.lower() in SUPPORTED and not p.name.startswith(".")
    )

    if not sources:
        print(f"No images found in {PHOTOS_DIR}")
        print("Drop .jpg / .png files there, then run this script again.")
        return []

    written: list[Path] = []
    for i, src in enumerate(sources, start=1):
        out_name = f"{i:02d}_{src.stem[:40]}.png"
        out_path = OUT_DIR / out_name
        try:
            frame = prepare_image(src, mode)
            frame.save(out_path, format="PNG", optimize=True)
            print(f"OK  {src.name}  ->  {out_path.name}  ({WIDTH}x{HEIGHT})")
            written.append(out_path)
        except Exception as exc:
            print(f"FAIL {src.name}: {exc}")

    print(f"\nDone: {len(written)} image(s) in {OUT_DIR}")
    return written


def sync_to_sd(files: list[Path]) -> None:
    if not SD_VOLUME.exists():
        print(f"SD volume not found at {SD_VOLUME} — skip sync.")
        print("Insert/format the card as MYSD, then re-run with --sync.")
        return

    # Remove old PNGs from SD root only (leave other files alone)
    for old in SD_VOLUME.glob("*.png"):
        try:
            old.unlink()
        except OSError as exc:
            print(f"Could not remove {old.name}: {exc}")

    for src in files:
        dst = SD_VOLUME / src.name
        shutil.copy2(src, dst)
        print(f"Copied to SD: {dst.name}")

    print(f"Synced {len(files)} file(s) to {SD_VOLUME}")
    print("Eject MYSD, insert into the board, press RESET.")


def main() -> int:
    parser = argparse.ArgumentParser(description="Resize photos for ESP32-S3-LCD-1.47")
    parser.add_argument(
        "--fit",
        action="store_true",
        help="Letterbox to fit (no crop). Default is --cover.",
    )
    parser.add_argument(
        "--cover",
        action="store_true",
        help="Fill the screen and crop edges (default).",
    )
    parser.add_argument(
        "--sync",
        action="store_true",
        help="Copy sd_ready/*.png to /Volumes/MYSD if mounted.",
    )
    args = parser.parse_args()
    mode = "fit" if args.fit else "cover"

    written = process_all(mode)
    if args.sync and written:
        sync_to_sd(written)
    elif written and not args.sync:
        print("Copy sd_ready/*.png to the SD card root, or re-run with --sync.")
    return 0 if written else 1


if __name__ == "__main__":
    raise SystemExit(main())
