#include "../src/hardware/Logbook.h"
#include "stubs/nvs.h"
#include <cassert>
#include <cstdio>
#include <cstring>
#include <map>
#include <string>
#include <vector>

namespace {
using Bytes=std::vector<uint8_t>;
using Records=std::map<std::string,Bytes>;
Records flash,pending;
enum class Fault { None, Open, Read, Write, Commit, Verify };
Fault fault=Fault::None;
int writes=0;
} // namespace

esp_err_t nvs_open(const char* name,nvs_open_mode_t mode,nvs_handle_t* handle) {
    assert(std::strcmp(name,"atc-tower")==0);
    if (fault==Fault::Open) return ESP_FAIL;
    if (mode==NVS_READONLY && flash.empty()) return ESP_ERR_NVS_NOT_FOUND;
    *handle=mode==NVS_READONLY?1:2;
    return ESP_OK;
}

void nvs_close(nvs_handle_t) { pending.clear(); }

esp_err_t nvs_get_blob(nvs_handle_t handle,const char* key,void* data,size_t* size) {
    auto item=flash.find(key);
    if (item==flash.end()) return ESP_ERR_NVS_NOT_FOUND;
    if (fault==Fault::Read || (handle==2 && fault==Fault::Verify)) return ESP_FAIL;
    const auto& b=item->second;
    if (b.size()>*size) return ESP_FAIL;
    *size=b.size();
    std::memcpy(data,b.data(),b.size());
    return ESP_OK;
}

esp_err_t nvs_set_blob(nvs_handle_t handle,const char* key,const void* data,size_t size) {
    assert(handle==2);
    ++writes;
    if (fault==Fault::Write) return ESP_FAIL;
    auto bytes=static_cast<const uint8_t*>(data);
    pending[key]=Bytes(bytes,bytes+size);
    return ESP_OK;
}

esp_err_t nvs_commit(nvs_handle_t handle) {
    assert(handle==2);
    if (fault==Fault::Commit) return ESP_FAIL;
    for (const auto& entry:pending) flash[entry.first]=entry.second;
    return ESP_OK;
}

namespace {
using namespace atc;

void randomOnly() {
    flash.clear();
    Career c;
    assert(logbook::load(c));
    assert(!c.finishRandom(-1,700) && !c.finishRandom(4,700));
    assert(!c.finishRandom(0,-1) && !c.finishRandom(0,701));
    for (int i=0;i<ShiftChoices;++i) assert(c.finishRandom(i,100*i));
    assert(!c.finishRandom(1,100) && !c.finishRandom(3,250));
    assert(logbook::save(c));
    Career restored;
    assert(logbook::load(restored));
    for (int i=0;i<ShiftChoices;++i)
        assert(restored.randomBest[i]==100*i && restored.best[i]==-1);
    assert(!restored.shifts && !restored.last && !restored.total());
}

// Simulate completing another shift even though the initial read failed.
// A later successful write must never replace a career that wasn't loaded.
void checkLocked(Fault failure) {
    const Records before=flash;
    const int count=writes;
    Career c;
    fault=failure;
    assert(!logbook::load(c));
    fault=Fault::None;
    c.finish(1,0);
    assert(!logbook::save(c));
    assert(writes==count && flash==before);
}

void upgrade() {
    const Career::Save original{1,1,0,{701,0,0,0}};
    const auto* bytes=reinterpret_cast<const uint8_t*>(&original);
    const Bytes legacy(bytes,bytes+28);
    flash={{"career",legacy}};
    checkLocked(Fault::Open);
    checkLocked(Fault::Read);
    flash["career"].resize(14);
    checkLocked(Fault::None);
    flash["career"]=legacy;
    flash["career"][0]=9; // Unknown legacy format.
    checkLocked(Fault::None);
    flash["career"]=legacy;
    Career c;
    assert(logbook::load(c) && c.best[0]==700 && c.shifts==1);
    assert(c.finish(2,380) && c.finishRandom(3,650));
    assert(logbook::save(c) && flash.at("career")==legacy);
    Career restored;
    assert(logbook::load(restored));
    assert(restored.shifts==2 && restored.last==2 && restored.best[0]==700);
    assert(restored.best[2]==380 && restored.total()==4 && restored.randomBest[3]==650);
    checkLocked(Fault::Read);
}

void interruptions() {
    flash.clear();
    Career c;
    assert(logbook::load(c));
    c.finish(0,550);
    assert(logbook::save(c));
    const auto first=flash.at("career-a");
    c.finish(0,700);
    for (Fault failure:{Fault::Write,Fault::Commit,Fault::Verify}) {
        fault=failure;
        assert(!logbook::save(c) && flash.at("career-a")==first);
    }
    fault=Fault::None;
    // A completed write with a failed readback can still survive restart.
    assert(logbook::load(c) && c.shifts==2 && c.best[0]==700);
    flash["career-b"][0]=33;
    checkLocked(Fault::None); // Never overwrite a newer, unknown schema.
    flash["career-b"][0]=2;
    flash["career-b"].resize(12); // A known partial write leaves A intact.
    assert(logbook::load(c) && c.shifts==1 && c.best[0]==550);
    c.finish(1,470);
    assert(logbook::save(c) && flash.at("career-a")==first);
    c.finish(2,620);
    assert(logbook::save(c));
    assert(logbook::load(c) && c.shifts==3 && c.best[1]==470 && c.best[2]==620);
}

void sound() {
    flash.clear();
    int level=3;
    bool muted=false;
    assert(logbook::loadSound(level,muted) && level==3 && !muted);
    Career c;
    assert(logbook::load(c));
    c.finish(0,700);
    assert(logbook::save(c));
    const auto score=flash.at("career-a");
    assert(!logbook::saveSound(0,false) && !logbook::saveSound(6,true));
    for (int v=1;v<=5;++v) for (bool m:{false,true}) {
        assert(logbook::saveSound(v,m));
        assert(logbook::loadSound(level,muted) && level==v && muted==m);
    }
    assert(flash.at("career-a")==score);
    for (Bytes bad:{Bytes{1},Bytes{0,1},Bytes{6,0},Bytes{4,2}}) {
        flash["sound"]=bad;
        assert(!logbook::loadSound(level,muted) && level==5 && muted);
        assert(logbook::load(c) && c.best[0]==700);
    }
    checkLocked(Fault::Read);
    assert(logbook::saveSound(4,false));
    assert(!logbook::save(c) && flash.at("career-a")==score);
}
} // namespace

void testStorage() {
    randomOnly();
    upgrade();
    interruptions();
    sound();
    std::fprintf(stderr,"Passed NVS migration, read failure protection, interrupted saves, random records and sound.\n");
}
