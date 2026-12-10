#ifndef SCENE_H
#define SCENE_H

// Состояние визуализируемой сцены.
struct Scene {
    float gap;          // ширина потенциального барьера d
    float sigma;        // характерная глубина проникновения δ
    float wavelength;   // длина волны λ
    float time;         // время анимации
    float rotX;         // наклон камеры
    float rotY;         // поворот камеры
    bool  autoRotate;   // автоматическое вращение
};

// Инициализация сцены значениями по умолчанию.
void scene_init(Scene* s);

// Упрощённый коэффициент прохождения T = exp(-2d/δ).
float scene_calc_T(const Scene* s);

// Волновое число k = 2π/λ.
float scene_calc_k(const Scene* s);

// Обновление времени анимации.
void scene_update(Scene* s, float dt);

#endif // SCENE_H
