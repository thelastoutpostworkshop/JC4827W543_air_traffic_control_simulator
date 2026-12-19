#include "Logbook.h"
#include <Preferences.h>
#include <cstring>

namespace atc::logbook {
namespace {
constexpr char Space[]="atc-tower", Key[]="career";
bool read(Preferences& prefs,Career::Save& data) {
    return prefs.getBytesLength(Key)==sizeof(data) &&
           prefs.getBytes(Key,&data,sizeof(data))==sizeof(data);
}
}
bool load(Career& career) {
    Preferences prefs;
    if (!prefs.begin(Space,false)) return false;
    Career::Save data{};
    const bool ok=!prefs.isKey(Key) || (read(prefs,data) && career.restore(data));
    prefs.end();
    return ok;
}

bool save(const Career& career) {
    Preferences prefs;
    if (!prefs.begin(Space,false)) return false;
    const auto data=career.pack();
    Career::Save check{};
    const bool ok=prefs.putBytes(Key,&data,sizeof(data))==sizeof(data) &&
                  read(prefs,check) && std::memcmp(&data,&check,sizeof(data))==0;
    prefs.end();
    return ok;
}
} // namespace atc::logbook
