#pragma once
#include "Canvas.h"

namespace atc {
inline constexpr Point Ridge[]={{80,31},{190,31},{190,64},{159,79},{123,84},{92,73},{80,58}};
inline constexpr Point Bay{112,164};
inline constexpr int BayRadius=20;

void diversionMap(Canvas& g,bool showFix,bool captured,bool risk);
} // namespace atc
