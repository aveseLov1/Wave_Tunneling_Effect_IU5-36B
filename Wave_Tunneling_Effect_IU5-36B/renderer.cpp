#include "renderer.h"
#include "common.h"
#include <GL/glut.h>
#include <cmath>
#include <cstdio>

namespace {
const float X_MIN = -6.0f;
const float X_MAX =  6.0f;
const float Y_MIN = -2.2f;
const float Y_MAX =  2.2f;
const float WAVE_AMP = 0.65f;

float amplitude_at(float x, const Scene* s) {
    const float left = -s->gap * 0.5f;
    const float right = s->gap * 0.5f;
    if (x < left) return WAVE_AMP;
    if (x <= right) return WAVE_AMP * expf(-(x - left) / s->sigma);
    return WAVE_AMP * expf(-s->gap / s->sigma);
}

void draw_text(float x, float y, const char* str) {
    glRasterPos2f(x, y);
    for (const char* p = str; *p; ++p)
        glutBitmapCharacter(GLUT_BITMAP_9_BY_15, *p);
}

void draw_barrier(const Scene* s) {
    const float width = s->gap;
    const float mid = 0.0f;
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    glColor4f(1.0f, 0.48f, 0.08f, 0.22f);
    glPushMatrix();
    glTranslatef(mid, 0.0f, 0.0f);
    glScalef(width, 4.2f, 1.2f);
    glutSolidCube(1.0);
    glPopMatrix();
    glDisable(GL_BLEND);

    glColor3f(1.0f, 0.62f, 0.18f);
    glLineWidth(2.0f);
    glBegin(GL_LINE_LOOP);
    glVertex3f(-width/2, Y_MIN, -0.02f);
    glVertex3f( width/2, Y_MIN, -0.02f);
    glVertex3f( width/2, Y_MAX, -0.02f);
    glVertex3f(-width/2, Y_MAX, -0.02f);
    glEnd();
}

void draw_wave_surface(const Scene* s) {
    const int nx = 260;
    const int ny = 36;
    const float k = scene_calc_k(s);
    const float phase = s->time * 3.0f;
    const float dx = (X_MAX - X_MIN) / nx;
    const float dy = (Y_MAX - Y_MIN) / ny;

    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    glDisable(GL_CULL_FACE);

    for (int i = 0; i < nx; ++i) {
        const float x0 = X_MIN + i * dx;
        const float x1 = x0 + dx;
        const float a0 = amplitude_at(x0, s);
        const float a1 = amplitude_at(x1, s);
        const float xm = 0.5f * (x0 + x1);
        const float left = -s->gap * 0.5f;
        const float right = s->gap * 0.5f;

        if (xm < left) glColor4f(0.10f, 0.78f, 1.0f, 0.92f);
        else if (xm <= right) glColor4f(1.0f, 0.58f, 0.12f, 0.95f);
        else glColor4f(0.20f, 1.0f, 0.48f, 0.92f);

        glBegin(GL_QUAD_STRIP);
        for (int j = 0; j <= ny; ++j) {
            const float y = Y_MIN + j * dy;
            const float taper = 0.88f + 0.12f * cosf(y * 0.7f);
            const float z0 = a0 * taper * sinf(k * x0 - phase);
            const float z1 = a1 * taper * sinf(k * x1 - phase);
            glVertex3f(x0, y, z0);
            glVertex3f(x1, y, z1);
        }
        glEnd();
    }
    glDisable(GL_BLEND);

    // Нулевая плоскость и разметка помогают видеть затухание амплитуды.
    glColor3f(0.28f, 0.34f, 0.43f);
    glLineWidth(1.0f);
    glBegin(GL_LINES);
    glVertex3f(X_MIN, 0, 0); glVertex3f(X_MAX, 0, 0);
    for (int i = -5; i <= 5; ++i) {
        glVertex3f((float)i, Y_MIN, 0);
        glVertex3f((float)i, Y_MAX, 0);
    }
    glEnd();
}

void draw_penetration_marker(const Scene* s) {
    const float left = -s->gap * 0.5f;
    const float x = left + s->sigma;
    glColor3f(1.0f, 0.9f, 0.2f);
    glLineWidth(3.0f);
    glBegin(GL_LINES);
    glVertex3f(left, 0.0f, 0.9f);
    glVertex3f(x, 0.0f, 0.9f);
    glVertex3f(x, -0.18f, 0.9f);
    glVertex3f(x,  0.18f, 0.9f);
    glEnd();
}
}

void renderer_draw(const Scene* s) {
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    glMatrixMode(GL_MODELVIEW);
    glLoadIdentity();
    glTranslatef(0.0f, -0.15f, -13.5f);
    glRotatef(s->rotX, 1, 0, 0);
    glRotatef(s->rotY, 0, 1, 0);

    draw_wave_surface(s);
    draw_barrier(s);
    draw_penetration_marker(s);

    // Подписи над тремя областями.
    glColor3f(0.35f, 0.85f, 1.0f);
    glRasterPos3f(-5.3f, 2.45f, 0.15f);
    const char* a = "INCIDENT WAVE";
    for (const char* p=a; *p; ++p) glutBitmapCharacter(GLUT_BITMAP_HELVETICA_12, *p);
    glColor3f(1.0f, 0.65f, 0.2f);
    glRasterPos3f(-0.65f, 2.45f, 0.15f);
    const char* b = "BARRIER";
    for (const char* p=b; *p; ++p) glutBitmapCharacter(GLUT_BITMAP_HELVETICA_12, *p);
    glColor3f(0.3f, 1.0f, 0.55f);
    glRasterPos3f(2.7f, 2.45f, 0.15f);
    const char* c = "TRANSMITTED WAVE";
    for (const char* p=c; *p; ++p) glutBitmapCharacter(GLUT_BITMAP_HELVETICA_12, *p);

}

void renderer_draw_overlay(const Scene* s) {
    glMatrixMode(GL_PROJECTION);
    glPushMatrix();
    glLoadIdentity();
    gluOrtho2D(0, glutGet(GLUT_WINDOW_WIDTH), 0, glutGet(GLUT_WINDOW_HEIGHT));
    glMatrixMode(GL_MODELVIEW);
    glPushMatrix();
    glLoadIdentity();
    glDisable(GL_DEPTH_TEST);

    const float transmission = scene_calc_T(s);
    const float h = (float)glutGet(GLUT_WINDOW_HEIGHT);
    char line[256];
    glColor3f(1, 1, 1);
    snprintf(line, sizeof(line), "WAVE TUNNELING | 3D MODEL");
    draw_text(18, h - 28, line);
    snprintf(line, sizeof(line), "Barrier width d = %.2f     Penetration depth delta = %.2f     Wavelength lambda = %.2f",
             s->gap, s->sigma, s->wavelength);
    draw_text(18, h - 50, line);
    snprintf(line, sizeof(line), "Amplitude at exit = exp(-d/delta) = %.4f", expf(-s->gap/s->sigma));
    draw_text(18, h - 72, line);
    snprintf(line, sizeof(line), "Transmission probability T = exp(-2d/delta) = %.4f  (%.1f%%)",
             transmission, transmission * 100.0f);
    draw_text(18, h - 94, line);
    draw_text(18, 22, "D/d: barrier width   S/s: penetration depth   W/w: wavelength   Arrows: rotate   R: auto-rotate   ESC: exit");

    glPopMatrix();
    glMatrixMode(GL_PROJECTION);
    glPopMatrix();
    glMatrixMode(GL_MODELVIEW);
    glEnable(GL_DEPTH_TEST);
}

void renderer_reshape(int w, int h) {
    if (h < 1) h = 1;
    glViewport(0, 0, w, h);
    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    gluPerspective(45.0, (double)w / (double)h, 0.1, 100.0);
    glMatrixMode(GL_MODELVIEW);
    glEnable(GL_DEPTH_TEST);
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    glClearColor(0.035f, 0.045f, 0.09f, 1.0f);
}
