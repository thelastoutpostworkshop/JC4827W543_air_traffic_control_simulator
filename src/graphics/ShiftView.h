#pragma once
#include "../input/Controls.h"

namespace atc {
void jet(Canvas& g,Point pos,float angle,float scale,Color color);
void warning(Canvas& g,int x,int y,Color tint=rgb(0xffc070));
void shiftHeader(Canvas& g,const Shift& shift);
void shiftMap(Canvas& g,const Controls& ui);
void shiftBar(Canvas& g,const Shift& shift);
} // namespace atc
