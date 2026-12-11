#include "input.h"
#include <GL/glut.h>
#include <algorithm>
#include <cstdlib>
#include <cstdio>

static float clampf(float v, float lo, float hi) {
    return std::max(lo, std::min(hi, v));
}

void input_keyboard(Scene* s, unsigned char key) {
    switch (key) {
        case 'a': case 'A': s->amplitude = clampf(s->amplitude + 0.1f, 0.1f, 2.0f); break;
        case 'z': case 'Z': s->amplitude = clampf(s->amplitude - 0.1f, 0.1f, 2.0f); break;
        case 'd': s->gap = clampf(s->gap + 0.1f, 0.2f, 5.0f); break;
        case 'D': s->gap = clampf(s->gap - 0.1f, 0.2f, 5.0f); break;
        case 's': s->sigma = clampf(s->sigma + 0.1f, 0.1f, 3.0f); break;
        case 'S': s->sigma = clampf(s->sigma - 0.1f, 0.1f, 3.0f); break;
        case 'w': s->wavelength = clampf(s->wavelength + 0.1f, 0.1f, 10.0f); break;
        case 'W': s->wavelength = clampf(s->wavelength - 0.1f, 0.1f, 10.0f); break;
        case '+': case '=': s->strands = std::min(24, s->strands + 1); break;
        case '-': s->strands = std::max(1, s->strands - 1); break;
        case 't': case 'T': s->showTheory = !s->showTheory; break;
        case 'l': case 'L': s->sourceOn = !s->sourceOn; break;
        case 'u': case 'U': s->unitMode = (s->unitMode + 1) % 3; break;
        case 'r': case 'R': s->autoRotate = !s->autoRotate; break;
        case 27: std::exit(0);
    }
}

void input_special(Scene* s, int key) {
    switch (key) {
        case GLUT_KEY_LEFT: s->rotY -= 5.0f; break;
        case GLUT_KEY_RIGHT: s->rotY += 5.0f; break;
        case GLUT_KEY_UP: s->rotX -= 5.0f; break;
        case GLUT_KEY_DOWN: s->rotX += 5.0f; break;
    }
}

void input_mouse(Scene* s, int button, int state, int x, int y, int width, int height) {
    if (button != GLUT_LEFT_BUTTON || state != GLUT_DOWN) return;
    const int yy = height - y;
    if (x >= width - 190 && yy >= height - 58 && yy <= height - 18) {
        s->showTheory = !s->showTheory;
        return;
    }
    if (s->showTheory) return;
    // Шесть горизонтальных регуляторов в верхней части окна.
    const int rows[] = {height - 130, height - 160, height - 190, height - 220, height - 250, height - 280};
    int selected = -1;
    for (int i = 0; i < 6; ++i) if (yy >= rows[i] - 10 && yy <= rows[i] + 10) selected = i;
    if (selected < 0) {
        if (x >= 18 && x <= 190 && yy >= 18 && yy <= 48) s->sourceOn = !s->sourceOn;
        if (x >= 205 && x <= 390 && yy >= 18 && yy <= 48) s->unitMode = (s->unitMode + 1) % 3;
        return;
    }
    const float f = clampf((x - 280.0f) / (width - 310.0f), 0.0f, 1.0f);
    switch (selected) {
        case 0: s->amplitude = 0.1f + f * 1.9f; break;
        case 1: s->gap = 0.2f + f * 4.8f; break;
        case 2: s->sigma = 0.1f + f * 2.9f; break;
        case 3: s->strands = 1 + (int)(f * 23.0f + 0.5f); break;
        case 4: s->transparency = f; break;
        case 5: s->wavelength = 0.1f + f * 9.9f; break;
    }
}
