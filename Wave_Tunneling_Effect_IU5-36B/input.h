#ifndef INPUT_H
#define INPUT_H
#include "scene.h"
void input_keyboard(Scene* s, unsigned char key);
void input_special(Scene* s, int key);
void input_mouse(Scene* s, int button, int state, int x, int y, int width, int height);
#endif
