#pragma once
#include "../gameplay/Career.h"

namespace atc::logbook {
bool load(Career& career);
bool save(const Career& career);
}
