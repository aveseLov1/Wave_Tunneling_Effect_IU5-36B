#include "app.h"
#include "renderer.h"
#include "input.h"
#include <GL/glut.h>
#include <cstdio>

static Scene g_scene;

static void on_display(void) {
    renderer_draw(&g_scene);
    renderer_draw_overlay(&g_scene);
    glutSwapBuffers();
}
static void on_reshape(int w, int h) { renderer_reshape(w, h); }
static void on_keyboard(unsigned char key, int x, int y) {
    (void)x; (void)y;
    input_keyboard(&g_scene, key);
    glutPostRedisplay();
}
static void on_special(int key, int x, int y) {
    (void)x; (void)y;
    input_special(&g_scene, key);
    glutPostRedisplay();
}
static void on_idle(void) {
    scene_update(&g_scene, 0.016f);
    glutPostRedisplay();
}

void app_init(int argc, char** argv) {
    scene_init(&g_scene);
    glutInit(&argc, argv);
    glutInitDisplayMode(GLUT_DOUBLE | GLUT_RGB | GLUT_DEPTH);
    glutInitWindowSize(1100, 760);
    glutCreateWindow("Волновое туннелирование — глубина проникновения");
    renderer_init_font();
    glutDisplayFunc(on_display);
    glutReshapeFunc(on_reshape);
    glutKeyboardFunc(on_keyboard);
    glutSpecialFunc(on_special);
    glutIdleFunc(on_idle);
}

void app_run(void) {
    std::printf("=== ВОЛНОВОЕ ТУННЕЛИРОВАНИЕ ===\n");
    std::printf("D/d — уменьшить/увеличить ширину барьера\n");
    std::printf("S/s — уменьшить/увеличить глубину проникновения\n");
    std::printf("W/w — уменьшить/увеличить длину волны\n");
    std::printf("Стрелки — вращение сцены; R — авто-вращение; ESC — выход\n\n");
    glutMainLoop();
}
