#include "scene.h"
#include "common.h"
#include <cmath>

void scene_init(Scene* s) {
    s->gap = DEFAULT_GAP;
    s->sigma = DEFAULT_SIGMA;
    s->wavelength = DEFAULT_WAVELEN;
    s->time = 0.0f;
    s->rotX = DEFAULT_ROT_X;
    s->rotY = DEFAULT_ROT_Y;
    s->autoRotate = true;
}

float scene_calc_T(const Scene* s) {
    // T - вероятность прохождения; квадрат амплитуды на выходе.
    return expf(-2.0f * s->gap / s->sigma);
}
float scene_calc_k(const Scene* s) {
    return 2.0f * (float)M_PI / s->wavelength;
}
void scene_update(Scene* s, float dt) {
    s->time += dt;
    if (s->autoRotate) s->rotY += 12.0f * dt;
}
