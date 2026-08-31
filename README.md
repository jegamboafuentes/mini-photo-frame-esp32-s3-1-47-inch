# Mini Photo Frame — ESP32-S3 1.47 inch

A digital photo frame firmware for the **Waveshare ESP32-S3-LCD-1.47** development board. It reads `.png` images from a microSD card and displays them on the built-in **172×320** IPS screen, with configurable RGB LED lighting and a phone-friendly WiFi config portal.

**Medium article about this project:** [Medium Post](https://medium.com/@jegamboafuentes/from-prompt-to-prototype-building-an-esp32-smart-photo-frame-with-cursor-ide-62b48bfcf4b9)

**Product:** [Waveshare ESP32-S3-LCD-1.47](https://www.waveshare.com/esp32-s3-lcd-1.47.htm)  
**Wiki / docs:** [Waveshare Wiki — ESP32-S3-LCD-1.47](https://www.waveshare.com/wiki/ESP32-S3-LCD-1.47)


<img src="https://github.com/jegamboafuentes/mini-photo-frame-esp32-s3-1-47-inch/blob/main/productImages/IMG_9430.jpeg?raw=true" alt="photoframe picture" width="50%">


---

## Features

### Slideshow

- Loops through `.png` files in the **root** of the SD card
- **5 seconds** per photo by default (configurable 1–120 s from the web UI)
- **Random or sequential** photo order
- Non-blocking slideshow loop using `millis()`

![photoframe picture](https://github.com/jegamboafuentes/mini-photo-frame-esp32-s3-1-47-inch/blob/main/productImages/GIF-2026-08-28-14-47-17.gif?raw=true)

### RGB LED

- **Random static color** per photo, or a **fixed color** you pick in the web UI
- **Intensity** adjustable from 0–100%
- No color cycling while a photo is shown

### WiFi config portal

Hold the **BOOT** button for **3 seconds** to enter config mode. The device creates an open WiFi hotspot and shows connection details on the LCD.

| | |
|---|---|
| **Network** | `esp32 mini frame` |
| **Password** | *(none — open network)* |
| **Web UI** | [http://192.168.4.1](http://192.168.4.1) |

**On the LCD:** config mode, SSID, “No password”, and IP address.

**Exit config mode:** short-press **BOOT**, or tap **Resume slideshow** on the web page.

### Web UI (phone / browser)

From [http://192.168.4.1](http://192.168.4.1) you can:

| Feature | Description |
|---------|-------------|
| **Upload photos** | Pick an image on your phone; the browser resizes it to **172×320** and saves it to the SD card |
| **Photo gallery** | See thumbnails of every `.png` on the device |
| **Delete photos** | Remove unwanted images from the SD card (with confirmation) |
| **Slide duration** | Seconds between photos (1–120) |
| **Photo order** | Random or sequential |
| **LED intensity** | 0–100% |
| **LED color** | Random per photo, or fixed color picker |
| **Resume slideshow** | Exit config mode and return to the frame |

Settings are saved in flash (NVS) and persist across reboots. The gallery refreshes automatically after uploads and deletions.


**Credits on the config page:**  
Developed by [Metaverse Professional](https://metaverseprofessional.tech/) · Author [Enrique Gamboa](https://enriquegamboa.info/)

<table>
  <tr>
    <th><b>Slideshow & LED Settings</b></th>
    <th><b>Upload Interface</b></th>
    <th><b>Device Photo Manager</b></th>
  </tr>
  <tr>
    <td><img src="https://github.com/jegamboafuentes/mini-photo-frame-esp32-s3-1-47-inch/blob/main/productImages/IMG_9483.PNG?raw=true" alt="Slideshow and LED settings screen" width="100%"></td>
    <td><img src="https://github.com/jegamboafuentes/mini-photo-frame-esp32-s3-1-47-inch/blob/main/productImages/IMG_9485.PNG?raw=true" alt="Upload options screen" width="100%"></td>
    <td><img src="https://github.com/jegamboafuentes/mini-photo-frame-esp32-s3-1-47-inch/blob/main/productImages/IMG_9487.PNG?raw=true" alt="Photos on device list screen" width="100%"></td>
  </tr>
</table>

### Desktop workflow

- Python helper script to **batch-resize photos** to 172×320 and copy them to the SD card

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

**Other**

| Function | GPIO |
|----------|------|
| RGB LED | 38 |
| BOOT (config trigger) | 0 |

---

## Software requirements

### Arduino IDE

1. Install **esp32** by Espressif Systems (≥ 3.0.2)
2. Install libraries:
   - [PNGdec](https://github.com/bitbank2/PNGdec) by Larry Bank

### Board settings (Arduino IDE)

| Setting | Value |
|---------|--------|
| Board | **Waveshare ESP32-S3-LCD-1.47** |
| USB CDC On Boot | **Enabled** |
| PSRAM | **Enabled** / OPI |
| Flash Size | **16 MB** |
| Partition Scheme | **16M Flash (3MB APP/9.9MB FATFS)** |
| Upload Speed | 921600 (or 115200 if upload fails) |

Serial Monitor: **115200** baud

**arduino-cli example:**

```bash
FQBN='esp32:esp32:waveshare_esp32_s3_lcd_147:CDCOnBoot=cdc,UploadSpeed=921600'
arduino-cli compile --fqbn "$FQBN" PhotoFrame
arduino-cli upload -p /dev/cu.usbmodem1101 --fqbn "$FQBN" PhotoFrame
```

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

### 3. Add photos

**Option A — WiFi upload (easiest on phone)**

1. Hold **BOOT** for 3 seconds
2. Connect to **`esp32 mini frame`**
3. Open **http://192.168.4.1**
4. Upload photos from your camera roll (auto-resized in the browser)

**Option B — Python batch resize (desktop)**

```bash
# Install dependency (once)
python3 -m pip install Pillow

# 1. Drop originals into photos/
# 2. Resize to 172×320 PNGs into sd_ready/
python3 resize_photos.py

# 3. Copy to SD card (when mounted at /Volumes/DISK_IMG)
python3 resize_photos.py --sync
```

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

## Managing photos on the device

While in config mode, scroll to **Photos on device** on the web page:

- Thumbnails show every `.png` in the SD card root
- Tap **Delete** to remove a photo (you’ll be asked to confirm)
- Tap **Refresh gallery** to reload the list
- The gallery updates automatically after uploads

Deleted photos are removed from the SD card immediately. The slideshow index is adjusted so it doesn’t reference missing files.

---

## Configuration

Settings can be changed from the **WiFi web UI** (hold BOOT 3s). They are stored in NVS and survive reboots.

| Setting | Default | Where |
|---------|---------|--------|
| Slide duration | 5 s | Web UI |
| Photo order | Random | Web UI |
| LED intensity | 80% | Web UI |
| LED color | Random per photo | Web UI |
| Backlight | 90 | `PhotoFrame.ino` (`Set_Backlight`) |

Edit `PhotoFrame/PhotoFrame.ino` only for boot/backlight behavior; slideshow and LED options live in NVS via the web UI.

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
    ├── Settings.*        # Saved slideshow / LED preferences (NVS)
    ├── WebConfig.*       # WiFi AP + web upload / gallery / settings UI
    ├── LCD_Text.*        # Config-mode LCD text (SSID, IP, instructions)
    ├── Display_ST7789.*  # LCD driver (ST7789, 172×320, offset 34)
    ├── SD_Card.*         # SDMMC init (Waveshare pinout, 1-bit)
    ├── LCD_Image.*       # PNG slideshow + PNGdec callbacks
    └── RGB_lamp.*        # Onboard RGB LED
```

Based on Waveshare’s official **LCD_Image** Arduino demo, extended with WiFi config, photo gallery, NVS settings, random/sequential order, LED control, and the Python resize/sync workflow.

![photoframe picture](https://github.com/jegamboafuentes/mini-photo-frame-esp32-s3-1-47-inch/blob/main/productImages/Codex%20Image%20Aug%2031,%202026,%2011_13_59%20AM.png?raw=true)

---

## Web API (config mode only)

| Method | Path | Description |
|--------|------|-------------|
| `GET` | `/api/settings` | Current slideshow / LED settings (JSON) |
| `POST` | `/api/settings` | Save settings |
| `GET` | `/api/photos` | List PNGs on SD card `[{name, size}, …]` |
| `POST` | `/api/photos/delete` | Delete a photo (`name` form field) |
| `POST` | `/upload` | Upload a resized PNG |
| `POST` | `/api/exit` | Exit config mode |
| `GET` | `/photos/{filename}` | Serve a PNG thumbnail |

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
| Images too large / decode fails | Run `resize_photos.py` or use the web upload (auto-resizes to **172×320**) |
| Can’t connect to WiFi AP | Network is **`esp32 mini frame`** — open, no password |
| Gallery empty after upload | Tap **Refresh gallery**; ensure PNGs are in the SD **root** |

---

## License

Firmware derived from [Waveshare ESP32-S3-LCD-1.47 demo code](https://www.waveshare.com/wiki/ESP32-S3-LCD-1.47). Use and modify freely for personal projects.

---

## Acknowledgments

- [Waveshare](https://www.waveshare.com/) — hardware and reference demos
- [PNGdec](https://github.com/bitbank2/PNGdec) — Larry Bank
