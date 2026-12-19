#include "../src/audio/Wave.h"
#include <cassert>
#include <vector>

namespace {
using Bytes=std::vector<uint8_t>;
void put32(Bytes& b,size_t pos,uint32_t value) {
    for (int i=0;i<4;++i) b[pos+i]=uint8_t(value>>(8*i));
}

Bytes makeWave(int rate,int bits) {
    Bytes b={'R','I','F','F',0,0,0,0,'W','A','V','E',
             'f','m','t',' ',16,0,0,0,1,0,1,0,0,0,0,0,0,0,0,0,
             uint8_t(bits/8),0,uint8_t(bits),0,
             'J','U','N','K',1,0,0,0,5,0,
             'd','a','t','a',uint8_t(3*bits/8),0,0,0};
    if (bits==8) b.insert(b.end(),{0,128,255});
    else b.insert(b.end(),{0,128,0,0,255,127});
    put32(b,4,uint32_t(b.size()-8));
    put32(b,24,rate);
    put32(b,28,rate*(bits/8));
    return b;
}
} // namespace

void testWave() {
    using radio::parseWave;
    assert(!parseWave(nullptr,64).pcm);
    for (int rate : {8000,12000,16000,24000}) for (int bits : {8,16}) {
        auto bytes=makeWave(rate,bits);
        for (size_t n=0;n<bytes.size();++n) assert(!parseWave(bytes.data(),n).pcm);
        // Force an odd memory address to exercise unaligned little-endian reads.
        bytes.insert(bytes.begin(),0);
        auto w=parseWave(bytes.data()+1,bytes.size()-1);
        assert(w.frames==3 && w.rate==rate && w.bits==bits);
        assert(w.sample(0)==-32768 && w.sample(1)==0);
        assert(w.sample(2)==(bits==8 ? 32512 : 32767));
        assert(w.sample(3)==0 && w.sample(UINT32_MAX)==0);
    }
    auto invalid=[](const Bytes& b) { return !parseWave(b.data(),b.size()).frames; };
    assert(invalid(makeWave(11025,8)));
    for (int pos : {0,8,12,16,20,22,28,32,34,46}) {
        auto b=makeWave(16000,16);
        b[pos]^=3;
        assert(invalid(b));
    }
    for (int pos : {4,16,40,50}) {
        auto b=makeWave(8000,8);
        put32(b,pos,UINT32_MAX);
        assert(invalid(b));
    }
    auto b=makeWave(16000,16);
    put32(b,50,5); // Incomplete signed sample.
    assert(invalid(b));
    put32(b,50,0);
    assert(invalid(b));
}
