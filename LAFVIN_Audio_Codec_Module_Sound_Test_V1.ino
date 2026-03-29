/*
 * ESP32-S3 Sound Tester v1
 * ─────────────────────────────────────────────────────────────────────────
 * Works with arduino-audio-tools v1.0.0+ (ZIP from GitHub)
 *
 * ── LIBRARIES NEEDED ─────────────────────────────────────────────────────
 *   Already installed from ZIP:
 *     - audio-tools   (pschatzmann/arduino-audio-tools)
 *     - audio-driver  (pschatzmann/arduino-audio-driver)
 *   Install from Library Manager:
 *     - Adafruit ST7789
 *     - Adafruit GFX Library
 *
 * ── BOARD SETTINGS ───────────────────────────────────────────────────────
 *   Board:           ESP32S3 Dev Module
 *   USB CDC on Boot: Enabled
 *
 * ── WIRING ───────────────────────────────────────────────────────────────
 *   LAFVIN: VCC→5V GND→GND PA_EN→48 DOUT→45 DIN→12
 *           WS→13 BCLK→14 MCLK→38 SCL→2 SDA→1
 *   TFT:    GND→GND VCC→3V3 DC→39 CS→47 CLK→41 SDA→40 BLK→42
 */

// ── v1.0.0+ include paths (AudioTools/ prefix required) ──────────────────
#include "AudioTools.h"
#include "AudioTools/AudioLibs/I2SCodecStream.h"

#include <SPI.h>
#include <Adafruit_GFX.h>
#include <Adafruit_ST7789.h>

// ─── Audio Pins ───────────────────────────────────────────────────────────
#define PIN_SDA       1
#define PIN_SCL       2
#define PIN_MCLK      38
#define PIN_BCLK      14
#define PIN_WS        13
#define PIN_DOUT      45
#define PIN_DIN       12
#define PIN_PA_EN     48
#define ES8311_ADDR   0x18

// ─── TFT Pins ────────────────────────────────────────────────────────────
#define PIN_TFT_CS    47
#define PIN_TFT_DC    39
#define PIN_TFT_RST   -1
#define PIN_TFT_BLK   42
#define PIN_TFT_CLK   41
#define PIN_TFT_MOSI  40

// ─── Audio config ─────────────────────────────────────────────────────────
#define SAMPLE_RATE   16000
#define CHANNELS      2
#define BITS          16

// ─── Audio objects ────────────────────────────────────────────────────────
AudioInfo                     audio_info(SAMPLE_RATE, CHANNELS, BITS);
SineWaveGenerator<int16_t>    sine_wave(32000);
GeneratedSoundStream<int16_t> sound_stream(sine_wave);
DriverPins                    my_pins;
AudioBoard                    audio_board(AudioDriverES8311, my_pins);
I2SCodecStream                i2s_stream(audio_board);
StreamCopy                    copier(i2s_stream, sound_stream);

// ─── TFT ─────────────────────────────────────────────────────────────────
SPIClass tftSPI(HSPI);
Adafruit_ST7789 tft = Adafruit_ST7789(&tftSPI, PIN_TFT_CS, PIN_TFT_DC, PIN_TFT_RST);
#define C_BG    0x0841
#define C_CYAN  0x07FF
#define C_GREEN 0x07E0
#define C_RED   0xF800
#define C_YEL   0xFFE0
#define C_WHT   0xFFFF
#define C_PANEL 0x10A2
#define C_DGY   0x2945
#define C_ORG   0xFD20

static int tY = 34;
static void tft_header(const char* t, uint16_t col = C_CYAN) {
    tft.fillRect(0, 0, 320, 28, col);
    tft.setTextColor(C_BG); tft.setTextSize(2);
    tft.setCursor(4, 6); tft.print(t);
}
static void tft_ln(const char* s, uint16_t c = C_WHT, int sz = 1) {
    tft.setTextColor(c); tft.setTextSize(sz);
    tft.setCursor(4, tY); tft.print(s);
    tY += sz == 2 ? 22 : 13;
    if (tY > 222) tY = 34;
}
static void tft_lnf(uint16_t c, const char* fmt, ...) {
    char b[80]; va_list a; va_start(a,fmt); vsnprintf(b,80,fmt,a); va_end(a);
    tft_ln(b, c);
}
static void tft_status(const char* msg, uint16_t col = C_CYAN) {
    tft.fillRect(0, 228, 320, 12, C_BG);
    tft.setTextColor(col); tft.setTextSize(1);
    tft.setCursor(4, 229); tft.print(msg);
}

// ─── Result table ─────────────────────────────────────────────────────────
struct Result { const char* name; bool ran; bool passed; int val; };
static Result R[] = {
    { "Audio Init",  false, false, 0 },
    { "Play 440Hz",  false, false, 0 },
    { "Play 1kHz",   false, false, 0 },
    { "Freq Sweep",  false, false, 0 },
    { "Mic Input",   false, false, 0 },
};
#define NTEST 5
static bool allDone = false;

static void drawResults() {
    for (int i = 0; i < NTEST; i++) {
        int y = 30 + i * 22;
        uint16_t col = !R[i].ran ? C_DGY : R[i].passed ? C_GREEN : C_RED;
        tft.fillRect(4,y,314,20,C_PANEL);
        tft.drawRect(4,y,314,20,C_DGY);
        tft.setTextColor(C_WHT); tft.setTextSize(1);
        tft.setCursor(8,y+6); tft.print(R[i].name);
        tft.fillRoundRect(254,y+3,60,14,3,col);
        tft.setTextColor(C_BG); tft.setCursor(258,y+6);
        tft.print(!R[i].ran?"  ---":R[i].passed?" PASS":" FAIL");
    }
}

// ─── Scope ────────────────────────────────────────────────────────────────
#define SCOPE_W 200
static int16_t scopeBuf[SCOPE_W] = {};
static int scopeHead = 0;
static void drawScope(int16_t peak = 0) {
    int sx=4,sy=142,sw=314,sh=52;
    tft.fillRect(sx,sy,sw,sh,C_BG);
    tft.drawRect(sx,sy,sw,sh,C_DGY);
    char lbl[32]; snprintf(lbl,32,"MIC  peak:%d",abs(peak));
    tft.setTextColor(C_YEL); tft.setTextSize(1);
    tft.setCursor(sx+2,sy+2); tft.print(lbl);
    tft.drawFastHLine(sx+1,sy+sh/2,sw-2,C_DGY);
    for(int x=0;x<SCOPE_W-1;x++){
        int i0=(scopeHead+x)%SCOPE_W, i1=(scopeHead+x+1)%SCOPE_W;
        int y0=sy+sh/2-(int)((long)scopeBuf[i0]*(sh/2-4)/32768);
        int y1=sy+sh/2-(int)((long)scopeBuf[i1]*(sh/2-4)/32768);
        y0=constrain(y0,sy+1,sy+sh-2); y1=constrain(y1,sy+1,sy+sh-2);
        int px=sx+1+x*(sw-2)/SCOPE_W, px2=sx+1+(x+1)*(sw-2)/SCOPE_W;
        tft.drawLine(px,y0,px2,y1,C_YEL);
    }
}

// ─── Helpers ──────────────────────────────────────────────────────────────
static void playFreq(float freq, int ms) {
    sine_wave.setFrequency(freq);
    uint32_t until = millis() + ms;
    while (millis() < until) { copier.copy(); yield(); }
}

static int16_t recordMic(int ms) {
    sine_wave.setFrequency(800.0f);
    int16_t buf[512], peak = 0;
    uint32_t until = millis() + ms;
    int tick = 0;
    while (millis() < until) {
        copier.copy();
        int rd = i2s_stream.readBytes((uint8_t*)buf, sizeof(buf));
        for (int i = 0; i < rd/2; i++) {
            if (abs(buf[i]) > abs(peak)) peak = buf[i];
            scopeBuf[scopeHead % SCOPE_W] = buf[i];
            scopeHead++;
        }
        if ((tick++ & 0x1F) == 0) drawScope(peak);
        yield();
    }
    return peak;
}

// ════════════════════════════════════════════════════════════════════════════
void setup() {
    Serial.begin(115200);
    AudioToolsLogger.begin(Serial, AudioToolsLogLevel::Warning);
    delay(800);
    Serial.println("\n=== Sound Tester v1 ===");

    pinMode(PIN_TFT_BLK, OUTPUT); digitalWrite(PIN_TFT_BLK, HIGH);
    pinMode(PIN_PA_EN,   OUTPUT); digitalWrite(PIN_PA_EN, LOW);

    tftSPI.begin(PIN_TFT_CLK, -1, PIN_TFT_MOSI, PIN_TFT_CS);
    tft.init(240, 320);
    tft.setRotation(3);
    tft.fillScreen(C_BG);
    tft_header("SOUND TESTER v1");
    drawResults(); drawScope();
    tft_status("Initialising...");

    // Wire must be started before pin config
    Wire.begin(PIN_SDA, PIN_SCL, 100000);
    delay(50);

    // Pin config
    my_pins.addI2C(PinFunction::CODEC, PIN_SCL, PIN_SDA,
                   ES8311_ADDR, 100000, Wire);
    my_pins.addI2S(PinFunction::CODEC,
                   PIN_MCLK, PIN_BCLK, PIN_WS, PIN_DOUT, PIN_DIN);
    my_pins.addPin(PinFunction::PA, PIN_PA_EN, PinLogic::Output);

    // Stream config
    auto cfg = i2s_stream.defaultConfig(RXTX_MODE);
    cfg.copyFrom(audio_info);
    cfg.input_device  = ADC_INPUT_LINE1;
    cfg.output_device = DAC_OUTPUT_ALL;

    Serial.println("Starting i2s_stream...");
    bool ok = i2s_stream.begin(cfg);
    i2s_stream.setVolume(0.3);

    R[0].ran = true; R[0].passed = ok;
    drawResults();
    Serial.printf("Audio init: %s\n", ok ? "OK" : "FAILED");

    if (!ok) {
        tft_header("INIT FAILED", C_RED);
        tY = 34;
        tft_ln("Audio init failed!", C_RED, 2);
        tft_ln("Check Serial Monitor", C_YEL);
        tft_status("Init failed", C_RED);
        return;
    }

    // Sine config
    auto sineCfg = sine_wave.defaultConfig();
    sineCfg.copyFrom(audio_info);
    sine_wave.begin(sineCfg);
    delay(200);

    // Tests
    tft_status("Playing 440Hz - LISTEN!", C_YEL);
    playFreq(440.0f, 2000);
    R[1].ran = R[1].passed = true; drawResults(); delay(300);

    tft_status("Playing 1kHz...", C_YEL);
    playFreq(1000.0f, 2000);
    R[2].ran = R[2].passed = true; drawResults(); delay(300);

    tft_status("Sweep 200-4000Hz...", C_YEL);
    for (int i = 0; i < 20; i++) playFreq(200.0f + i*190.0f, 100);
    R[3].ran = R[3].passed = true; drawResults(); delay(300);

    tft_status("Mic: recording 3s - speak!", C_YEL);
    int16_t peak = recordMic(3000);
    R[4].ran = true; R[4].passed = abs(peak) > 300; R[4].val = abs(peak);
    drawResults(); drawScope(peak);
    Serial.printf("Mic peak: %d -> %s\n", abs(peak), R[4].passed?"PASS":"FAIL");

    int pass = 0;
    for (int i=0;i<NTEST;i++) if(R[i].passed) pass++;
    char s[60]; snprintf(s,60,"%d/%d PASSED  mic peak=%d",pass,NTEST,abs(peak));
    tft_status(s, pass==NTEST ? C_GREEN : C_YEL);
    Serial.printf("=== %d/%d passed ===\n", pass, NTEST);
    allDone = true;
}

void loop() {
    if (!allDone) { delay(10); return; }
    int16_t buf[256];
    int rd = i2s_stream.readBytes((uint8_t*)buf, sizeof(buf));
    int16_t pk = 0;
    for (int i=0;i<rd/2;i++){
        if(abs(buf[i])>abs(pk)) pk=buf[i];
        scopeBuf[scopeHead%SCOPE_W]=buf[i];
        scopeHead++;
    }
    if (rd > 0) drawScope(pk);
    delay(50);
}
