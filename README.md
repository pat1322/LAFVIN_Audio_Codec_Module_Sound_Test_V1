# 🔊 ESP32-S3 Sound Tester v1

A quick hardware validation sketch for the **LAFVIN Audio Codec Module** (ES8311) paired with an **ESP32-S3** and an **ST7789 TFT display**. Runs five automated tests and displays pass/fail results on-screen with a live microphone oscilloscope.

---

## ✨ Features

- Automated 5-step audio test suite with on-screen results table
- Plays 440 Hz and 1 kHz sine tones through the ES8311 DAC + amplifier
- Frequency sweep from 200 Hz → 4 kHz
- Live microphone capture with oscilloscope waveform on TFT
- Serial monitor output for all test results
- Colour-coded PASS / FAIL badges on the ST7789 display

---

## 🛒 Hardware Required

| Component | Details |
|-----------|---------|
| ESP32-S3 Dev Module | Any standard ESP32-S3 board |
| LAFVIN Audio Codec Module | ES8311 codec, onboard PA |
| ST7789 TFT Display | 240 × 320 px |

---

## 🔌 Wiring

### LAFVIN Audio Codec Module → ESP32-S3

| Module Pin | ESP32-S3 GPIO |
|-----------|---------------|
| VCC | 5V |
| GND | GND |
| PA_EN | GPIO 48 |
| DOUT | GPIO 45 |
| DIN | GPIO 12 |
| WS | GPIO 13 |
| BCLK | GPIO 14 |
| MCLK | GPIO 38 |
| SCL | GPIO 2 |
| SDA | GPIO 1 |

### ST7789 TFT → ESP32-S3

| TFT Pin | ESP32-S3 GPIO |
|---------|---------------|
| GND | GND |
| VCC | 3.3V |
| DC | GPIO 39 |
| CS | GPIO 47 |
| CLK | GPIO 41 |
| SDA (MOSI) | GPIO 40 |
| BLK | GPIO 42 |

---

## 📚 Libraries

Install the following before compiling:

| Library | Source |
|---------|--------|
| `arduino-audio-tools` (v1.0.0+) | [pschatzmann/arduino-audio-tools](https://github.com/pschatzmann/arduino-audio-tools) — install via ZIP |
| `arduino-audio-driver` | [pschatzmann/arduino-audio-driver](https://github.com/pschatzmann/arduino-audio-driver) — install via ZIP |
| `Adafruit ST7789` | Arduino Library Manager |
| `Adafruit GFX Library` | Arduino Library Manager |

---

## ⚙️ Board Settings (Arduino IDE)

| Setting | Value |
|---------|-------|
| Board | ESP32S3 Dev Module |
| USB CDC on Boot | Enabled |

---

## 🧪 Test Suite

| # | Test | Pass Condition |
|---|------|---------------|
| 1 | Audio Init | ES8311 codec initialises over I2C |
| 2 | Play 440 Hz | 2-second tone plays without error |
| 3 | Play 1 kHz | 2-second tone plays without error |
| 4 | Freq Sweep | 200 Hz → 4 kHz sweep completes |
| 5 | Mic Input | Mic peak amplitude > 300 during 3-second capture |

After all tests the display shows a summary and the microphone scope runs continuously in the `loop()`.

---

## 🚀 Getting Started

1. Wire up hardware per the tables above.
2. Install all required libraries.
3. Select **ESP32S3 Dev Module** and enable **USB CDC on Boot**.
4. Upload the sketch.
5. Open the Serial Monitor at **115200 baud** to see detailed output.
6. Speak into the microphone during the Mic Input test.

---

## 📄 License

MIT License — see [LICENSE](LICENSE_SoundTester) for details.  
© 2026 Patrick Perez
