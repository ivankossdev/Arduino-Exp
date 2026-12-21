#ifndef MOVESHAPE_MV_H
#define MOVESHAPE_MV_H
#include "mShape.h"
#include "config.h"


extern MShape mShape;
void mvCord(int16_t x, int16_t y);
void mvDown();
void mvLeft();
void mvUp();
void downAndRight();
void upAndRight();
void downAndLeft();
void upAndLeft();
void stepTowardsTarget();

#endif
