#ifndef INPUT_H
#define INPUT_H

#include "scene.h"

// Обработка обычных клавиш
void input_keyboard(Scene* s, unsigned char key);

// Обработка специальных клавиш (стрелки)
void input_special(Scene* s, int key);

#endif // INPUT_H
