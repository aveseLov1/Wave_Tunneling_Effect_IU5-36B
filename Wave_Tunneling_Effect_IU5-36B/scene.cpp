#include "scene.h"
#include "common.h"
#include <cmath>

void scene_init(Scene* s) {
    s->gap = 1.6f;
    s->sigma = 1.0f;
    s->wavelength = 0.8f;
    s->amplitude = 0.75f;
    s->time = 0.0f;
    s->rotX = -18.0f;
    s->rotY = 28.0f;
    s->transparency = 0.28f;
    s->strands = 9;
    s->unitMode = 0;
    s->autoRotate = true;
    s->sourceOn = true;
    s->showTheory = false;
}

float scene_calc_T(const Scene* s) {
    // Упрощённая оценка: T ≈ exp(-2d/δ), не точное решение Шрёдингера.
    return expf(-2.0f * s->gap / s->sigma);
}

float scene_calc_k(const Scene* s) {
    return 2.0f * (float)M_PI / s->wavelength;
}

void scene_update(Scene* s, float dt) {
    s->time += dt;
    if (s->autoRotate && !s->showTheory) s->rotY += 9.0f * dt;
}

float scene_display_value(float nm, int mode) {
    if (mode == 1) return nm / 1000.0f; // нм -> мкм
    if (mode == 2) return nm * 10.0f;   // нм -> Å
    return nm;
}

const char* scene_unit_name(int mode) {
    if (mode == 1) return "мкм";
    if (mode == 2) return "Å";
    return "нм";
}
