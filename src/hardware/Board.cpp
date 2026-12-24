#include "Board.h"
#include "../audio/Intro.h"
#include "../audio/Radio.h"
#include "../graphics/Transfer.h"
#include "VoicePack.h"

#include <Arduino.h>
#include <Arduino_GFX_Library.h>
#include <SPI.h>
#if ATC_RESISTIVE
#include "ResistiveTouch.h"
#else
#include <TAMC_GT911.h>
#include <Wire.h>
#endif
#include <driver/i2s_std.h>
#include <inttypes.h>
#include <string.h>

namespace board {
namespace {

constexpr int width = atc::Width;
constexpr int height = atc::Height;
constexpr int backlight = 1;
// A contiguous internal-RAM staging area for partial PSRAM rows.
alignas(16) uint16_t strip[atc::Damage::tile*width];
Arduino_ESP32QSPI bus(45 /* CS */, 47 /* SCK */, 21, 48, 40, 39 /* D0..D3 */);
Arduino_NV3041A display(&bus, GFX_NOT_DEFINED, 0 /* landscape */, true /* IPS */);
bool touchReady = false;

#if !ATC_RESISTIVE
TAMC_GT911 panel(8 /* SDA */, 4 /* SCL */, 3 /* INT */, 38 /* reset */, width, height);

bool readRegister(uint16_t reg, uint8_t *data, size_t count) {
  Wire.beginTransmission(GT911_ADDR1);
  Wire.write(highByte(reg));
  Wire.write(lowByte(reg));
  if (Wire.endTransmission(false) != 0 || Wire.requestFrom(GT911_ADDR1, count) != count) {
    return false;
  }
  for (size_t i = 0; i < count; ++i) {
    data[i] = Wire.read();
  }
  return true;
}

bool beginTouch() {
  // TAMC_GT911 reads the 185-byte configuration block in one transaction.
  if (!Wire.setBufferSize(256)) {
    return false;
  }
  panel.begin(GT911_ADDR1);
  Wire.setClock(400000);
  Wire.setTimeOut(10);
  // The controller may still be applying its configuration after reset.
  for (int attempt = 0; attempt < 3; ++attempt) {
    uint8_t id[4];
    if (readRegister(GT911_PRODUCT_ID, id, sizeof(id)) &&
        id[0] == '9' && id[1] == '1' && id[2] == '1') {
      return true;
    }
    delay(10);
  }
  return false;
}

#endif

cue::Chime chime;
cue::Intro intro;
uint32_t introStarted=0, introTx=0;
bool reportIntro=false;
i2s_chan_handle_t speaker = nullptr;
constexpr int dmaCount = 8;
radio::Radio* pilot=nullptr;
cue::Block mixed;
int requested=0, submitted=0;
size_t offset=sizeof(mixed);
uint32_t lastWriteMs=0, lastRevision=0;
volatile uint32_t nonSilentBlocks=0;

// Called after transmission, before the driver clears the buffer for silence.
// Only inspect a few samples here. Logging stays in the main loop.
bool IRAM_ATTR sent(i2s_chan_handle_t, i2s_event_data_t* event, void*) {
  const auto* pcm = static_cast<const int16_t*>(event->dma_buf);
  if (pcm && event->size >= 32 && (pcm[4] || pcm[8] || pcm[12])) {
    nonSilentBlocks = nonSilentBlocks + 1;
  }
  return false;
}

esp_err_t beginSpeaker() {
  i2s_chan_config_t channel = I2S_CHANNEL_DEFAULT_CONFIG(I2S_NUM_0, I2S_ROLE_MASTER);
  channel.dma_frame_num = cue::frames;
  channel.dma_desc_num = dmaCount;
  channel.auto_clear_after_cb = true;  // Silence once each buffer has played.
  esp_err_t result = i2s_new_channel(&channel, &speaker, nullptr);
  if (result != ESP_OK) {
    return result;
  }

  const i2s_std_config_t config = {
      .clk_cfg = I2S_STD_CLK_DEFAULT_CONFIG(cue::sampleRate),
      .slot_cfg = I2S_STD_PHILIPS_SLOT_DEFAULT_CONFIG(I2S_DATA_BIT_WIDTH_16BIT, I2S_SLOT_MODE_STEREO),
      .gpio_cfg = {
          .mclk = I2S_GPIO_UNUSED,
          .bclk = GPIO_NUM_42,
          .ws = GPIO_NUM_2,
          .dout = GPIO_NUM_41,
          .din = I2S_GPIO_UNUSED,
          .invert_flags = {},
      },
  };
  result = i2s_channel_init_std_mode(speaker, &config);
  if (result == ESP_OK) {
    i2s_event_callbacks_t callbacks = {};
    callbacks.on_sent = sent;
    result = i2s_channel_register_event_callback(speaker, &callbacks, nullptr);
  }
  if (result == ESP_OK) {
    result = i2s_channel_enable(speaker);
  }
  if (result != ESP_OK) {
    i2s_del_channel(speaker);
    speaker = nullptr;
    return result;
  }

  chime.init();
  return ESP_OK;
}

void play(int blocks) {
  if (!speaker || pilot->muted) return;
  requested=blocks;
  submitted=0;
  service();
}

// Mix onto the existing stream so accepting a touch never cuts off a pilot.
void mixBlock() {
  if (intro.active()) {
    if (pilot->active() || submitted<requested) intro.stop();
    intro.render(mixed,pilot->muted?0:pilot->volume);
    return;
  }
  const bool talking=pilot->active();
  pilot->render(mixed);
  if (submitted>=requested) return;
  const auto& tone=chime.block(submitted++,requested);
  if (pilot->muted) return;
  const int divisor=talking ? 9 : 3;
  for (int i=0;i<cue::frames;++i) {
    const int16_t value=mixed[i].left+tone[i].left*pilot->volume/divisor;
    mixed[i]={value,value};
  }
}

}  // namespace

void startupError(const char* title,const char* hint) {
  display.fillScreen(atc::rgb(0x071827));
  display.setTextSize(2);
  display.setTextColor(atc::rgb(0x40dcff));
  display.setCursor(24,58);
  display.print("Tower Control");
  display.setTextColor(atc::rgb(0xffc070));
  display.setCursor(24,108);
  display.print(title);
  display.setTextColor(atc::rgb(0xf1f8ff));
  display.setCursor(24,153);
  display.print(hint);
  display.setCursor(24,190);
  display.print("Serial diagnostics at 115200 baud.");
}

bool begin(radio::Radio& receiver) {
  pilot=&receiver;
  Serial.printf("[board] flash=%" PRIu32 " PSRAM=%" PRIu32 " free PSRAM=%" PRIu32
                " heap=%" PRIu32 " bytes\n",
                ESP.getFlashChipSize(), ESP.getPsramSize(), ESP.getFreePsram(), ESP.getFreeHeap());
  pinMode(backlight, OUTPUT);
  digitalWrite(backlight, LOW);
  if (!display.begin(32000000) || display.width() != width || display.height() != height) {
    Serial.println("[display] NV3041A initialization failed");
    return false;
  }
  display.fillScreen(0);
  digitalWrite(backlight, HIGH);
  Serial.println("[display] NV3041A 480x272 RGB565 QSPI 32 MHz");

  // Keep both devices deselected until SD enters SPI mode. Only the R board
  // needs this bus after startup. The display uses a separate QSPI host.
#if ATC_RESISTIVE
  pinMode(Resistive::TouchCS, OUTPUT);
  digitalWrite(Resistive::TouchCS, HIGH);
  static SPIClass peripherals(HSPI);
#else
  SPIClass peripherals(HSPI);
  touchReady = beginTouch();
  Serial.println(touchReady ? "[touch] GT911 detected at 0x5D" : "[touch] GT911 unavailable");
  if (!touchReady) {
    startupError("GT911 touch unavailable","Check the panel and restart.");
    return false;
  }
#endif
  const int loaded=radio::loadEmbedded();
  Serial.printf("[radio] %d/%d embedded WAVs ready\n",loaded,radio::ClipCount);
  pinMode(SdCS, OUTPUT);
  digitalWrite(SdCS, HIGH);
  const bool spiReady = peripherals.begin(12 /* SCK */, 13 /* MISO */, 11 /* MOSI */, SdCS);
  if (spiReady) {
    loadVoicePack(peripherals,radio::assets,radio::waves,radio::ClipCount);
    digitalWrite(SdCS, HIGH);
  } else {
    Serial.println("[radio] HSPI unavailable, using embedded voices");
  }
#if ATC_RESISTIVE
  touchReady = spiReady && Resistive::begin(display,peripherals);
  if (!touchReady) {
    Serial.println("[touch] XPT2046 initialization failed");
    startupError("XPT2046 touch unavailable","Check the panel and restart.");
    return false;
  }
#endif
  const esp_err_t result = beginSpeaker();
  Serial.printf("[audio] I2S 48 kHz 16-bit stereo %s\n", esp_err_to_name(result));
  return true;
}

void present(uint16_t *pixels, int y, int rows) {
  if (pixels && y >= 0 && y < height && rows > 0 && rows <= height - y) {
    // Arduino_GFX's mutable bitmap overload transfers the whole strip in bulk.
    display.draw16bitRGBBitmap(0, y, pixels, width, rows);
  }
}

void presentTileRun(const uint16_t* frame, int x, int y, int w, int h, bool fast) {
  if (fast) {
    // The strip already contains high byte first. GFX's big-endian path
    // sends it directly and completes the QSPI transaction before returning.
    if (atc::packTransfer(strip,frame,{x,y,w,h}))
      display.draw16bitBeRGBBitmap(x,y,strip,w,h);
    return;
  }
  if (!frame || !atc::validTransfer({x,y,w,h})) return;
  for (int i=0;i<h;++i)
    memcpy(strip+i*w,frame+(y+i)*width+x,w*sizeof(uint16_t));
  display.draw16bitRGBBitmap(x,y,strip,w,h);
}

#if ATC_DEVELOPER_MODE
bool checkTransfer(const uint16_t* frame, int x, int y, int w, int h) {
  if (!atc::packTransfer(strip,frame,{x,y,w,h})) return false;
  const auto* wire=reinterpret_cast<const uint8_t*>(strip);
  for (int row=0;row<h;++row) {
    const uint16_t* src=frame+(y+row)*width+x;
    for (int col=0;col<w;++col,wire+=2) {
      if (wire[0]!=(src[col]>>8) || wire[1]!=(src[col]&255)) return false;
    }
  }
  return true;
}

#endif

bool touch(int &x, int &y) {
  if (!touchReady) {
    return false;
  }
#if ATC_RESISTIVE
  return Resistive::read(x,y);
#else
  static uint32_t lastPoll = 0;
  static bool down = false;
  static int failures = 0;
  static int lastX, lastY;
  const uint32_t now = millis();
  if (now - lastPoll >= 8) {
    lastPoll = now;
    // Read status, track ID and first X/Y together. Unlike TAMC's read(), keep
    // the previous contact between reports and bound reads on a bus error.
    uint8_t data[6];
    if (!readRegister(GT911_POINT_INFO, data, sizeof(data))) {
      if (failures < 3) ++failures;
      if (failures == 3) down = false;
      x = lastX;
      y = lastY;
      return down;
    }
    failures = 0;
    if (data[0] & 0x80) {
      Wire.beginTransmission(GT911_ADDR1);
      Wire.write(highByte(GT911_POINT_INFO));
      Wire.write(lowByte(GT911_POINT_INFO));
      Wire.write(uint8_t{0});  // Acknowledge this report.
      Wire.endTransmission();

      // Native landscape coordinates match TAMC's ROTATION_INVERTED.
      lastX = data[2] | (data[3] << 8);
      lastY = data[4] | (data[5] << 8);
      down = (data[0] & 0x0F) == 1 && lastX < width && lastY < height;
    }
  }
  if (down) {
    x = lastX;
    y = lastY;
  }
  return down;
#endif
}

void startIntro() {
  if (!speaker || pilot->muted || pilot->active()) return;
  intro.start();
  requested=submitted=0;
  introStarted=millis();
  introTx=nonSilentBlocks;
  reportIntro=true;
  service();
}

void stopIntro() {
  if (!intro.active()) return;
  intro.stop();
  reportIntro=false;
  service();
}

void acknowledge() {
  play(cue::selectionBlocks);
}

void testSpeaker() {
  play(cue::testBlocks);
}

void service() {
  const uint32_t now=millis();
  if (lastRevision!=pilot->revision) {
    lastRevision=pilot->revision;
    Serial.printf("[radio] %s %s volume=%d muted=%d queued=%d nonzero TX=%lu\n",
        pilot->active()?pilot->callsign():"idle",pilot->active()?pilot->caption():"",
        pilot->volume,int(pilot->muted),pilot->pending(),(unsigned long)nonSilentBlocks);
  }
  if (!speaker) {
    // Keep captions running even on a board without working I2S.
    static uint32_t last=0;
    if (!pilot->active()) last=now;
    else if (now-last>=10) {
      last+=10;
      pilot->render(mixed);
    }
    return;
  }
  if (reportIntro && !intro.active() && offset==sizeof(mixed) && now-lastWriteMs>=100) {
    reportIntro=false;
    Serial.printf("[intro] finished in %lu ms, nonzero TX=%lu\n",
        (unsigned long)(now-introStarted),(unsigned long)(nonSilentBlocks-introTx));
  }
  // The driver has 80 ms of DMA buffering. Only consume more audio once
  // the previous block has been accepted, retaining partial writes.
  for (int n=0;n<=dmaCount;++n) {
    if (offset==sizeof(mixed)) {
      if (submitted>=requested && !pilot->active() && !intro.active()) return;
      mixBlock();
      offset=0;
      lastWriteMs=now;
    }
    const auto* bytes=reinterpret_cast<const uint8_t*>(mixed);
    size_t written=0;
    const auto result=i2s_channel_write(speaker,bytes+offset,sizeof(mixed)-offset,&written,0);
    if ((result!=ESP_OK && result!=ESP_ERR_TIMEOUT) || now-lastWriteMs>1200) {
      Serial.printf("[audio] I2S stalled (%s), retaining captions\n",esp_err_to_name(result));
      speaker=nullptr;
      return;
    }
    offset+=written;
    if (offset<sizeof(mixed)) return;
  }
}

}  // namespace board
