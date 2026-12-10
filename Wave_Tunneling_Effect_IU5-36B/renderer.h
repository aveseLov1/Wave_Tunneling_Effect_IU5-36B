#ifndef RENDERER_H
#define RENDERER_H

#include "scene.h"

// Инициализация шрифта с поддержкой русского языка.
void renderer_init_font(void);

// Отрисовка всей 3D-сцены.
void renderer_draw(const Scene* s);

// Отрисовка русскоязычной справочной информации поверх 3D-сцены.
void renderer_draw_overlay(const Scene* s);

// Настройка проекции при изменении размера окна.
void renderer_reshape(int w, int h);

#endif // RENDERER_H
