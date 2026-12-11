#include "app.h"
#include "renderer.h"
#include "input.h"
#include <GL/glut.h>
#include <cstdio>

static Scene g_scene;
static void on_display(void) { renderer_draw(&g_scene); renderer_draw_overlay(&g_scene); glutSwapBuffers(); }
static void on_reshape(int w, int h) { renderer_reshape(w, h); }
static void on_keyboard(unsigned char key, int, int) { input_keyboard(&g_scene, key); glutPostRedisplay(); }
static void on_special(int key, int, int) { input_special(&g_scene, key); glutPostRedisplay(); }
static void on_mouse(int button, int state, int x, int y) {
    input_mouse(&g_scene, button, state, x, y, glutGet(GLUT_WINDOW_WIDTH), glutGet(GLUT_WINDOW_HEIGHT));
    glutPostRedisplay();
}
static void on_idle(void) { scene_update(&g_scene, 0.016f); glutPostRedisplay(); }

void app_init(int argc, char** argv) {
    scene_init(&g_scene);
    glutInit(&argc, argv);
    glutInitDisplayMode(GLUT_DOUBLE | GLUT_RGB | GLUT_DEPTH);
    glutInitWindowSize(1280, 850);
    glutCreateWindow("Квантовое туннелирование — интерактивная 3D-модель");
    renderer_init_font();
    glutDisplayFunc(on_display);
    glutReshapeFunc(on_reshape);
    glutKeyboardFunc(on_keyboard);
    glutSpecialFunc(on_special);
    glutMouseFunc(on_mouse);
    glutIdleFunc(on_idle);
}

void app_run(void) {
    std::printf("=== КВАНТОВОЕ ТУННЕЛИРОВАНИЕ ===\n");
    std::printf("Мышь: нажимайте на ползунки и кнопки интерфейса.\n");
    std::printf("A/Z — амплитуда; D/d — ширина барьера; S/s — глубина проникновения; W/w — длина волны.\n");
    std::printf("+/- — количество линий; T — теория; L — источник; U — единицы; R — вращение; ESC — выход.\n");
    glutMainLoop();
}
