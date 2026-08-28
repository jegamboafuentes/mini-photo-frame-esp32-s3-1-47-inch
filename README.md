# Mini Photo Frame — ESP32-S3 1.47 inch

A digital photo frame firmware for the **Waveshare ESP32-S3-LCD-1.47** development board. It reads `.png` images from a microSD card and displays them on the built-in **172×320** IPS screen, with a random RGB LED color per photo.

**Product:** [Waveshare ESP32-S3-LCD-1.47](https://www.waveshare.com/esp32-s3-lcd-1.47.htm)  
**Wiki / docs:** [Waveshare Wiki — ESP32-S3-LCD-1.47](https://www.waveshare.com/wiki/ESP32-S3-LCD-1.47)

---

## Features

- Loops through `.png` files in the **root** of the SD card
- **5 seconds** per photo (configurable)
- **Random slideshow order** (optional; can use sequential order instead)
- **Random static RGB LED color** per photo (no color cycling while a photo is shown)
- Non-blocking slideshow loop using `millis()`
- Python helper script to **resize photos** to 172×320 and copy them to the SD card

---

## Hardware

| Component | Details |
|-----------|---------|
| Board | Waveshare ESP32-S3-LCD-1.47 (ESP32-S3R8, 8 MB PSRAM, 16 MB Flash) |
| Display | ST7789, 172×320 IPS |
| Storage | microSD via SDMMC (1-bit mode on this board) |

### Pin map

**LCD (SPI)**

| Signal | GPIO |
|--------|------|
| MOSI | 45 |
| SCLK | 40 |
| CS | 42 |
| DC | 41 |
| RST | 39 |
| Backlight | 48 |

**microSD (SDMMC)**

| Signal | GPIO |
|--------|------|
| CMD | 15 |
| CLK | 14 |
| D0 | 16 |
| D1 | 18 |
| D2 | 17 |
| D3 | 21 |

**RGB LED:** GPIO 38

---

## Software requirements

### Arduino IDE

1. Install **esp32** by Espressif Systems (≥ 3.0.2)
2. Install libraries:
   - [GFX Library for Arduino](https://github.com/moononournation/Arduino_GFX) (optional if using this demo’s native ST7789 driver)
   - [PNGdec](https://github.com/bitbank2/PNGdec) by Larry Bank

### Board settings (Arduino IDE)

| Setting | Value |
|---------|--------|
| Board | **Waveshare ESP32-S3-LCD-1.47** (or ESP32S3 Dev Module) |
| USB CDC On Boot | **Enabled** |
| PSRAM | **Enabled** / OPI |
| Flash Size | **16 MB** |
| Partition Scheme | **16M Flash (3MB APP/9.9MB FATFS)** |
| Upload Speed | 921600 (or 115200 if upload fails) |

Serial Monitor: **115200** baud

---

## Quick start

### 1. Flash the firmware

Open `PhotoFrame/PhotoFrame.ino` in the Arduino IDE, select the board settings above, and upload.

### 2. Prepare the SD card

The ESP32 requires **FAT32** with **MBR** partition scheme (not exFAT or NTFS).

**macOS example:**

```bash
diskutil list
diskutil eraseDisk FAT32 DISK_IMG MBRFormat /dev/diskN
```

Replace `diskN` with your SD card device (e.g. `disk4`). Use a volume name you prefer (`DISK_IMG`, `MYSD`, etc.).

### 3. Add photos (easy workflow)

This repo includes `resize_photos.py` to batch-resize images for the display.

```bash
# Install dependency (once)
python3 -m pip install Pillow

# 1. Drop originals into photos/
# 2. Resize to 172×320 PNGs into sd_ready/
python3 resize_photos.py

# 3. Copy to SD card (when mounted at /Volumes/DISK_IMG)
python3 resize_photos.py --sync
```

**Options:**

| Flag | Effect |
|------|--------|
| `--cover` | Fill screen, crop edges (**default**) |
| `--fit` | Letterbox with black bars (full image visible) |
| `--sync` | Copy `sd_ready/*.png` to `/Volumes/DISK_IMG` |

Edit `SD_VOLUME` in `resize_photos.py` if your card mounts under a different name.

### 4. Run

1. Copy `.png` files to the **root** of the SD card (not inside a subfolder)
2. Insert the card into the board slot (fully seated)
3. Connect USB and press **RESET**

---

## Configuration

Edit `PhotoFrame/PhotoFrame.ino`:

```cpp
static const uint32_t SLIDE_TICKS = 1000;  // 1000 × 5 ms delay ≈ 5 seconds per photo
bool RANDOM_ORDER = true;                  // true = random order, false = sequential
```

Other tunables:

| File | Setting | Description |
|------|---------|-------------|
| `PhotoFrame.ino` | `Set_Backlight(90)` | Screen brightness (0–100) |
| `SD_Card.cpp` | SDMMC 1-bit mode | Required for reliable mount on this board |
| `LCD_Image.h` | `MAX_IMAGE_WIDTH` | Max PNG width (320 for landscape-friendly images) |

---

## Project structure

```
.
├── README.md
├── resize_photos.py      # Resize photos → sd_ready/ (+ optional SD sync)
├── photos/               # Drop your original images here (not committed)
├── sd_ready/             # Generated 172×320 PNGs for the SD card
└── PhotoFrame/
    ├── PhotoFrame.ino    # Main sketch
    ├── Display_ST7789.*  # LCD driver (ST7789, 172×320, offset 34)
    ├── SD_Card.*         # SDMMC init (Waveshare pinout)
    ├── LCD_Image.*       # PNG slideshow + PNGdec callbacks
    └── RGB_lamp.*        # Onboard RGB LED
```

Based on Waveshare’s official **LCD_Image** Arduino demo, extended with random slideshow order, static random LED colors, and the Python resize/sync workflow.

---

## Troubleshooting

| Problem | Fix |
|---------|-----|
| `SD failed` / `mount_to_vfs failed` | Use **FAT32 + MBR**; format the card again; reseat the card |
| `No PNGs found` | Put `.png` files in the **root** of the card, not in a folder |
| Garbled SD folder names on Windows | Card was exFAT/NTFS — reformat as FAT32 (MBR) |
| Serial monitor gibberish | Set baud rate to **115200** |
| Upload port busy | Close Serial Monitor before uploading |
| Card wiped unexpectedly | Do **not** use `format_if_mount_failed = true` in SD init (disabled in this project) |
| Images too large / decode fails | Run `resize_photos.py` — target size is **172×320** |

---

## License

Firmware derived from [Waveshare ESP32-S3-LCD-1.47 demo code](https://www.waveshare.com/wiki/ESP32-S3-LCD-1.47). Use and modify freely for personal projects.

---

## Acknowledgments

- [Waveshare](https://www.waveshare.com/) — hardware and reference demos
- [PNGdec](https://github.com/bitbank2/PNGdec) — Larry Bank
- [Arduino_GFX](https://github.com/moononournation/Arduino_GFX) — moononournation (reference ecosystem)
