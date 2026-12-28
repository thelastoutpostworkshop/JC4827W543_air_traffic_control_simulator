#pragma once
#include "../input/Controls.h"

namespace atc {
void skyline(Canvas& g,int scenario);
void animateSky(Canvas& g,int scenario,uint32_t ms);
void drawMenu(Canvas& g,const Controls& ui);
void drawAbout(Canvas& g,Page page);
void pauseMenu(Canvas& g,const Controls& ui);
void lessonPrompt(Canvas& g,int step);
void homeShortcut(Canvas& g,bool inShift);
void replayBar(Canvas& g,const Controls& ui);
void stars(Canvas& g,int x,int y,int earned);
}
