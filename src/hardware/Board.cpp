#include "Board.h"
#include "../audio/Cue.h"

#include <Arduino.h>
#include <Arduino_GFX_Library.h>
#include <TAMC_GT911.h>
#include <Wire.h>
#include <driver/i2s_std.h>
#include <inttypes.h>
#include <string.h>

namespace board {
namespace {

constexpr int width = 480;
constexpr int height = 272;
constexpr int backlight = 1;
// A contiguous internal-RAM staging area for partial PSRAM rows.
alignas(4) uint16_t strip[16*width];
Arduino_ESP32QSPI bus(45 /* CS */, 47 /* SCK */, 21, 48, 40, 39 /* D0..D3 */);
Arduino_NV3041A display(&bus, GFX_NOT_DEFINED, 0 /* landscape */, true /* IPS */);
TAMC_GT911 panel(8 /* SDA */, 4 /* SCL */, 3 /* INT */, 38 /* reset */, width, height);
bool touchReady = false;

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

cue::Chime chime;
i2s_chan_handle_t speaker = nullptr;
constexpr int dmaCount = 8;
int requested = 0, submitted = 0;
size_t offset = 0;
uint32_t startedMs = 0, reportAtMs = 0;
volatile uint32_t nonSilentBlocks = 0;
uint32_t initialBlocks = 0;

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
  if (!speaker) {
    Serial.println("[audio] I2S unavailable");
    return;
  }
  requested = blocks;
  submitted = 0;
  offset = 0;
  initialBlocks = nonSilentBlocks;
  startedMs = millis();
  service();
}

}  // namespace

bool begin() {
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

  touchReady = beginTouch();
  Serial.println(touchReady ? "[touch] GT911 detected at 0x5D" : "[touch] GT911 unavailable");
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

void presentTileRun(const uint16_t* frame, int x, int y, int w, int h) {
  if (w<=0 || h<=0 || x<0 || x+w>width || y<0 || y+h>height || h>16) return;
  for (int i=0;i<h;++i)
    memcpy(strip+i*w,frame+(y+i)*width+x,w*sizeof(uint16_t));
  display.draw16bitRGBBitmap(x,y,strip,w,h);
}

bool touch(int &x, int &y) {
  if (!touchReady) {
    return false;
  }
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
}

void acknowledge() {
  play(cue::selectionBlocks);
}

void testSpeaker() {
  play(cue::testBlocks);
}

void service() {
  if (!requested) return;
  if (submitted < requested && millis() - startedMs > 1200) {
    Serial.printf("[audio] stalled, submitted %d/%d blocks\n", submitted, requested);
    requested = 0;
    return;
  }
  while (submitted < requested) {
    const auto& block = chime.block(submitted, requested);
    const auto* bytes = reinterpret_cast<const uint8_t*>(block);
    size_t written = 0;
    const esp_err_t result = i2s_channel_write(speaker, bytes + offset,
                                              sizeof(block) - offset, &written, 0);
    if (result != ESP_OK && result != ESP_ERR_TIMEOUT) {
      requested = 0;
      Serial.printf("[audio] write failed %s\n", esp_err_to_name(result));
      return;
    }
    offset += written;
    if (offset < sizeof(block)) return; // DMA queue full. Retry on the next loop.
    offset = 0;
    if (++submitted == requested) reportAtMs = millis() + (dmaCount + 2) * 10;
  }
  if (int32_t(millis() - reportAtMs) >= 0) {
    Serial.printf("[audio] %d ms submitted=%d nonzero TX blocks=%lu total=%lu\n",
                  requested * 10, submitted, (unsigned long)(nonSilentBlocks - initialBlocks),
                  (unsigned long)nonSilentBlocks);
    requested = 0;
  }
}

}  // namespace board
