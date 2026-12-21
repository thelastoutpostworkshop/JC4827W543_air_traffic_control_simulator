#include "Logbook.h"
#include <nvs.h>
#include <cstring>

namespace atc::logbook {
namespace {
constexpr char Space[]="atc-tower";
constexpr const char* Slots[]={"career-a","career-b"};
constexpr uint32_t Version=2;
static_assert(sizeof(Career::Save)==28);

// Use the NVS status code directly. Preferences::isKey cannot distinguish a
// missing save on a new board from an error while looking up an existing one.
enum class Read { Missing, Complete, Short, Error };
class Store {
    nvs_handle_t handle=0;
    esp_err_t status;
public:
    explicit Store(nvs_open_mode_t mode) : status(nvs_open(Space,mode,&handle)) {}
    ~Store() { if (status==ESP_OK) nvs_close(handle); }

    template<class T>
    Read read(const char* key,T& data) const {
        size_t length=sizeof(data);
        const auto result=status==ESP_OK?nvs_get_blob(handle,key,&data,&length):status;
        if (result==ESP_ERR_NVS_NOT_FOUND) return Read::Missing;
        if (result!=ESP_OK) return Read::Error;
        return length==sizeof(data)?Read::Complete:Read::Short;
    }

    template<class T>
    bool write(const char* key,const T& data) {
        if (status!=ESP_OK || nvs_set_blob(handle,key,&data,sizeof(data))!=ESP_OK ||
            nvs_commit(handle)!=ESP_OK) return false;
        T check{};
        return read(key,check)==Read::Complete && std::memcmp(&data,&check,sizeof(data))==0;
    }
};

struct Snapshot {
    uint32_t version,sequence;
    Career::Save fixed;
    uint32_t random[ShiftChoices];

    bool unpack(Career& out) const {
        if (!out.restore(fixed)) return false;
        for (int i=0;i<ShiftChoices;++i) {
            if (random[i]>701) return false;
            out.randomBest[i]=int(random[i])-1;
        }
        return true;
    }
};

// Only write to the slot opposite the latest verified snapshot. This also
// leaves the original 'career' blob intact when upgrading from the prototype.
int nextSlot=-1;
uint32_t nextSequence=1;
struct Sound { uint8_t volume,muted; };
} // namespace

bool load(Career& career) {
    nextSlot=-1;
    Store store(NVS_READONLY);
    Career loaded;
    int latest=-1;
    uint32_t sequence=0;
    bool interrupted=false;
    for (int slot=0;slot<2;++slot) {
        Snapshot data{};
        const Read result=store.read(Slots[slot],data);
        if (result==Read::Missing) continue;
        // Never overwrite an unknown format or treat a read error as empty.
        if (result==Read::Error || data.version!=Version) return false;
        if (result==Read::Short) {
            interrupted=true;
            continue;
        }
        Career candidate;
        if (!data.unpack(candidate)) return false;
        // Alternating snapshots are consecutive, even across UINT32_MAX.
        if (latest<0 || data.sequence==sequence+1u) {
            loaded=candidate;
            sequence=data.sequence;
            latest=slot;
        } else if (sequence!=data.sequence+1u) return false;
    }
    if (latest<0) {
        Career::Save legacy{};
        const Read result=store.read("career",legacy);
        if (result==Read::Missing) {
            if (interrupted) return false;
        } else if (result!=Read::Complete || !loaded.restore(legacy)) return false;
    }
    career=loaded;
    nextSlot=latest==0?1:0;
    nextSequence=sequence+1u;
    return true;
}

bool save(const Career& career) {
    if (nextSlot<0) return false;
    Snapshot data{Version,nextSequence,career.pack(),{}};
    for (int i=0;i<ShiftChoices;++i) data.random[i]=uint32_t(career.randomBest[i]+1);
    Store store(NVS_READWRITE);
    if (!store.write(Slots[nextSlot],data)) return false;
    nextSlot=1-nextSlot;
    ++nextSequence;
    return true;
}

bool loadSound(int& volume,bool& muted) {
    Sound sound{};
    const Read result=Store(NVS_READONLY).read("sound",sound);
    if (result==Read::Missing) return true;
    if (result!=Read::Complete || sound.volume<1 || sound.volume>5 || sound.muted>1)
        return false;
    volume=sound.volume;
    muted=sound.muted!=0;
    return true;
}

bool saveSound(int volume,bool muted) {
    if (volume<1 || volume>5) return false;
    return Store(NVS_READWRITE).write("sound",Sound{uint8_t(volume),uint8_t(muted)});
}
} // namespace atc::logbook
