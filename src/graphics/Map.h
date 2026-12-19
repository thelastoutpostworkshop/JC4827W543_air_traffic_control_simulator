#pragma once
#include "Canvas.h"
namespace atc {
void drawMap(Canvas& g);
// Scored shifts use Port Alder (0, 1) or Lake Haven (2, 3), day then night.
void drawMap(Canvas& g,int scenario);
}
