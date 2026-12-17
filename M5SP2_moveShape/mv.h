#ifndef _MV_H
#define _MV_H

#include "Arduino.h"
#include "drawShape.h"
#include "config.h"
#include "Shape.h"
#include "Wall.h"

// Функции
void Logic_1();
void drawFrame();
bool constrainToWalls(Shape& s);
bool resolveCollision(Shape& a, Shape& b);
bool checkShapeWallCollision(Shape& s, const Wall& wall);

// Глобальные переменные
extern DrawShape drawShape;
extern Shape shapes[MAX_SHAPES];
extern Wall walls[MAX_WALLS];
extern int shapeCount;
extern int wallCount;

#endif
