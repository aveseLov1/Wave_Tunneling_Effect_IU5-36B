#ifndef COMMON_H
#define COMMON_H

#include <math.h>

#ifndef M_PI
#define M_PI 3.14159265358979323846f
#endif

// Размеры визуальных элементов сцены.
const float BLOCK_W = 4.0f;
const float BLOCK_H = 3.0f;
const float BLOCK_D = 2.0f;

// Начальные значения параметров модели.
const float DEFAULT_GAP      = 1.5f;
const float DEFAULT_SIGMA    = 1.0f;
const float DEFAULT_WAVELEN  = 0.8f;

// Положение камеры.
const float DEFAULT_ROT_X = -20.0f;
const float DEFAULT_ROT_Y =  30.0f;
const float CAMERA_DIST   = 14.0f;

#endif // COMMON_H
