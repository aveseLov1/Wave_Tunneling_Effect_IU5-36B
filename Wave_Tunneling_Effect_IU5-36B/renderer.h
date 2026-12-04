#ifndef RENDERER_H
#define RENDERER_H

#include "scene.h"

// Отрисовка всей сцены
void renderer_draw(const Scene* s);

// Отрисовка информационного оверлея (2D текст поверх 3D)
void renderer_draw_overlay(const Scene* s);

// Настройка проекции при изменении размера окна
void renderer_reshape(int w, int h);

#endif // RENDERER_H
