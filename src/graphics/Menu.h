#pragma once
#include "../input/Controls.h"

namespace atc {
void skyline(Canvas& g,int scenario);
void drawMenu(Canvas& g,const Controls& ui);
void homeShortcut(Canvas& g,bool inShift);
void replayBar(Canvas& g,const Controls& ui);
void stars(Canvas& g,int x,int y,int earned);
}
