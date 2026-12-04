#ifndef SCENE_H
#define SCENE_H

// Состояние сцены
struct Scene {
    float gap;          // ширина зазора d
    float sigma;        // глубина проникновения σ
    float wavelength;   // длина волны λ
    float time;         // время анимации
    float rotX;         // наклон камеры
    float rotY;         // поворот камеры
    bool  autoRotate;   // авто-вращение
};

// Инициализация сцены значениями по умолчанию
void scene_init(Scene* s);

// Коэффициент прохождения T = exp(-2d/σ)
float scene_calc_T(const Scene* s);

// Волновое число k = 2π/λ
float scene_calc_k(const Scene* s);

// Обновление времени анимации
void scene_update(Scene* s, float dt);

#endif // SCENE_H
