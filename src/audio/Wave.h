#pragma once
#include <stddef.h>
#include <stdint.h>
#include <string.h>

namespace radio {
struct Asset {
    const char* name;
    const uint8_t* data;
    size_t size;
};

// A view into a WAV file in flash or PSRAM. Samples may be unaligned.
struct Wave {
    const uint8_t* pcm=nullptr;
    uint32_t frames=0;
    int rate=0;
    int bits=0;

    int16_t sample(uint32_t index) const {
        if (index>=frames) return 0;
        if (bits==8) return int16_t((int(pcm[index])-128)*256);
        const uint8_t* p=pcm+2*index;
        const int word=p[0] | (int(p[1])<<8);
        return int16_t(word<32768 ? word : word-65536);
    }
};

inline Wave parseWave(const uint8_t* data,size_t size) {
    auto le16=[](const uint8_t* p) { return int(p[0]) | (int(p[1])<<8); };
    auto le32=[&](const uint8_t* p) { return uint32_t(le16(p)) | (uint32_t(le16(p+2))<<16); };
    if (!data || size<12 || memcmp(data,"RIFF",4) || memcmp(data+8,"WAVE",4)) return {};
    const uint32_t riff=le32(data+4);
    if (riff<4 || riff>size-8) return {};

    Wave wave;
    const size_t end=size_t(riff)+8;
    size_t pos=12;
    while (pos<end) {
        if (end-pos<8) return {};
        const uint8_t* chunk=data+pos;
        const uint32_t bytes=le32(chunk+4);
        pos+=8;
        if (bytes>end-pos) return {};
        const uint8_t* p=data+pos;
        if (!memcmp(chunk,"fmt ",4)) {
            if (wave.bits || bytes<16 || le16(p)!=1 || le16(p+2)!=1) return {};
            const uint32_t rate=le32(p+4);
            if (rate!=8000 && rate!=12000 && rate!=16000 && rate!=24000) return {};
            wave.rate=int(rate);
            wave.bits=le16(p+14);
            if (wave.bits!=8 && wave.bits!=16) return {};
            if (le16(p+12)!=wave.bits/8 || le32(p+8)!=rate*(wave.bits/8)) return {};
        } else if (!memcmp(chunk,"data",4)) {
            if (!wave.bits || wave.pcm || !bytes || bytes%(wave.bits/8)) return {};
            wave.pcm=p;
            wave.frames=bytes/(wave.bits/8);
        }
        pos+=bytes;
        // RIFF pads odd chunks to a word boundary between chunks. Some
        // encoders omit the last pad byte when the file ends with 8-bit PCM.
        if ((bytes&1) && pos<end) ++pos;
    }
    return wave.frames ? wave : Wave{};
}
} // namespace radio
