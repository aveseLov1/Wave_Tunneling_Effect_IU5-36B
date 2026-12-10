#include "input.h"
#include "common.h"
#include <GL/glut.h>
#include <cstdio>
#include <cstdlib>

void input_keyboard(Scene* s, unsigned char key) {
    switch (key) {
        case 'd': s->gap += 0.1f; break; // увеличить ширину барьера
        case 'D': s->gap = (s->gap > 0.2f) ? s->gap - 0.1f : 0.1f; break;
        case 's': s->sigma += 0.1f; break; // увеличить глубину проникновения
        case 'S': s->sigma = (s->sigma > 0.2f) ? s->sigma - 0.1f : 0.1f; break;
        case 'w': s->wavelength += 0.05f; break; // увеличить длину волны
        case 'W': s->wavelength = (s->wavelength > 0.15f) ? s->wavelength - 0.05f : 0.1f; break;
        case 'r': case 'R': s->autoRotate = !s->autoRotate; break;
        case 27: std::exit(0);
    }
    std::printf("Ширина барьера d = %.2f | Глубина проникновения δ = %.2f | Длина волны λ = %.2f | Прохождение T = %.4f\n",
                s->gap, s->sigma, s->wavelength, scene_calc_T(s));
}

void input_special(Scene* s, int key) {
    switch (key) {
        case GLUT_KEY_LEFT:  s->rotY -= 5.0f; break;
        case GLUT_KEY_RIGHT: s->rotY += 5.0f; break;
        case GLUT_KEY_UP:    s->rotX -= 5.0f; break;
        case GLUT_KEY_DOWN:  s->rotX += 5.0f; break;
    }
}
