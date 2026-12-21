#pragma once
#include "../gameplay/Career.h"

namespace atc::logbook {
// A failed load locks career writes until a successful reload. In-memory
// play and sound preferences stay available while the stored data is safe.
bool load(Career& career);
bool save(const Career& career);
bool loadSound(int& volume,bool& muted);
bool saveSound(int volume,bool muted);
} // namespace atc::logbook
