#ifndef SCENE_H
#define SCENE_H

struct Scene {
    float gap;          // ширина барьера, внутренние единицы = нм
    float sigma;        // глубина проникновения, нм
    float wavelength;   // длина волны, нм
    float amplitude;    // относительная амплитуда
    float time;
    float rotX;
    float rotY;
    float transparency; // 0..1, прозрачность барьера
    int strands;         // число волновых линий
    int unitMode;        // 0 нм, 1 мкм, 2 Å
    bool autoRotate;
    bool sourceOn;
    bool showTheory;
};

void scene_init(Scene* s);
float scene_calc_T(const Scene* s);
float scene_calc_k(const Scene* s);
void scene_update(Scene* s, float dt);
float scene_display_value(float nm, int unitMode);
const char* scene_unit_name(int unitMode);

#endif
