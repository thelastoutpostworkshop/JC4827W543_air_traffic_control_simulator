#pragma once
#include "../gameplay/Shift.h"

namespace atc {
// Both arrays have ShiftCount entries. Draw and hit-test the returned poses
// so waiting aircraft remain individually selectable on the apron.
void layoutShift(const Shift& s,Pose* poses,Box* labels);
} // namespace atc
