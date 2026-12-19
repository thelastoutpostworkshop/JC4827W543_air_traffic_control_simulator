#include "VoicePack.h"
#include <Arduino.h>
#include <SD.h>
#include <SPI.h>
#include <esp_heap_caps.h>

namespace board {
void loadVoicePack(const radio::Asset* assets,radio::Wave* waves,size_t count) {
    constexpr int clk=12, miso=13, mosi=11, cs=10;
    constexpr size_t budget=3*1024*1024, maxFile=256*1024;
    SPIClass card(HSPI); // The QSPI display uses the other SPI host.
    pinMode(cs,OUTPUT);
    digitalWrite(cs,HIGH);
    if (!card.begin(clk,miso,mosi,cs) || !SD.begin(cs,card,10000000,"/sd",1,false)) {
        Serial.println("[radio] No mounted microSD, using embedded voices");
        return;
    }

    size_t used=0, loaded=0, rejected=0;
    for (size_t i=0;i<count;++i) {
        char path[96];
        const int n=snprintf(path,sizeof(path),"/PortAlder/%s.wav",assets[i].name);
        if (n<0 || size_t(n)>=sizeof(path)) continue;
        File file=SD.open(path,FILE_READ);
        if (!file) continue;
        const size_t size=file.size();
        if (file.isDirectory() || size<44 || size>maxFile || size>budget-used) {
            ++rejected;
            continue;
        }
        auto* data=static_cast<uint8_t*>(heap_caps_malloc(size,MALLOC_CAP_SPIRAM|MALLOC_CAP_8BIT));
        if (!data) {
            ++rejected;
            continue;
        }
        const auto wav=file.read(data,size)==size ? radio::parseWave(data,size) : radio::Wave{};
        if (!wav.frames || wav.frames>uint32_t(wav.rate)*5) {
            heap_caps_free(data);
            ++rejected;
            continue;
        }
        // Keep the backing bytes alive for this boot. Playback never reads SD.
        waves[i]=wav;
        used+=size;
        ++loaded;
    }
    SD.end();
    Serial.printf("[radio] microSD %u replacements (%u bytes), %u rejected, rest embedded\n",
                  unsigned(loaded),unsigned(used),unsigned(rejected));
}
} // namespace board
