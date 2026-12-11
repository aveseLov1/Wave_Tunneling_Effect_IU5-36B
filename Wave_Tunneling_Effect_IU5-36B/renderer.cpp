
#include "renderer.h"
#include "common.h"

#include <GL/glut.h>

#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <vector>

#include <ft2build.h>
#include FT_FREETYPE_H>

namespace {

const float X0 = -5.5f;
const float X1 =  5.5f;

const float CUBE_X = 5.9f;
const float CUBE_Y = 2.25f;
const float CUBE_Z = 1.6f;

FT_Library ftLibrary = nullptr;
FT_Face ftFace = nullptr;
bool fontReady = false;


// ==================================================
// UTF-8
// ==================================================

unsigned int utf8_next(const unsigned char*& p) {

    if (!*p)
        return 0;

    unsigned int c;

    if (*p < 0x80) {
        c = *p++;
        return c;
    }

    if ((*p & 0xE0) == 0xC0 && p[1]) {
        c = ((*p & 31) << 6) | (p[1] & 63);
        p += 2;
        return c;
    }

    if ((*p & 0xF0) == 0xE0 && p[1] && p[2]) {
        c = ((*p & 15) << 12)
          | ((p[1] & 63) << 6)
          | (p[2] & 63);

        p += 3;
        return c;
    }

    if ((*p & 0xF8) == 0xF0 &&
        p[1] && p[2] && p[3]) {

        c = ((*p & 7) << 18)
          | ((p[1] & 63) << 12)
          | ((p[2] & 63) << 6)
          | (p[3] & 63);

        p += 4;
        return c;
    }

    ++p;
    return '?';
}


// ==================================================
// ОТРИСОВКА СИМВОЛА
// ==================================================

void glyph(unsigned int cp) {

    if (!fontReady ||
        FT_Load_Char(ftFace, cp, FT_LOAD_RENDER))
        return;

    FT_GlyphSlot g = ftFace->glyph;
    const FT_Bitmap& bm = g->bitmap;

    const int w = static_cast<int>(bm.width);
    const int h = static_cast<int>(bm.rows);

    const float advance =
        static_cast<float>(g->advance.x) / 64.0f;

    if (w <= 0 || h <= 0) {
        glBitmap(0, 0, 0, 0, advance, 0, nullptr);
        return;
    }

    const int stride = (w + 7) / 8;

    std::vector<GLubyte> bits(
        static_cast<size_t>(stride) * h,
        0
    );

    const int pitch = bm.pitch;
    const int absPitch = std::abs(pitch);

    for (int row = 0; row < h; ++row) {

        const int sr =
            pitch >= 0 ? row : h - 1 - row;

        const unsigned char* src =
            bm.buffer + sr * absPitch;

        const int dr = h - 1 - row;

        for (int col = 0; col < w; ++col) {

            unsigned char v = 0;

            if (bm.pixel_mode == FT_PIXEL_MODE_GRAY) {
                v = src[col];
            }
            else if (bm.pixel_mode == FT_PIXEL_MODE_MONO) {
                v = (src[col / 8] &
                    (0x80 >> (col % 8))) ? 255 : 0;
            }

            if (v > 80) {
                bits[
                    static_cast<size_t>(dr) * stride
                    + col / 8
                ] |= static_cast<GLubyte>(
                    0x80 >> (col % 8)
                );
            }
        }
    }

    glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
    glPixelStorei(GL_UNPACK_LSB_FIRST, GL_FALSE);

    glBitmap(
        w,
        h,
        -static_cast<GLfloat>(g->bitmap_left),
        static_cast<GLfloat>(h - g->bitmap_top),
        advance,
        0.0f,
        bits.data()
    );
}


// ==================================================
// ТЕКСТ 2D
// ==================================================

void text(float x, float y, const char* str) {

    if (!str)
        return;

    glRasterPos2f(x, y);

    if (!fontReady) {

        for (const unsigned char* p =
                 reinterpret_cast<const unsigned char*>(str);
             *p;
             ++p) {

            if (*p < 128) {
                glutBitmapCharacter(
                    GLUT_BITMAP_9_BY_15,
                    *p
                );
            }
        }

        return;
    }

    const unsigned char* p =
        reinterpret_cast<const unsigned char*>(str);

    while (*p)
        glyph(utf8_next(p));
}


// ==================================================
// ТЕКСТ 3D
// ==================================================

void world_text(
    float x,
    float y,
    float z,
    const char* str
) {

    if (!str)
        return;

    glRasterPos3f(x, y, z);

    const unsigned char* p =
        reinterpret_cast<const unsigned char*>(str);

    if (!fontReady) {

        while (*p) {
            unsigned int c = utf8_next(p);

            if (c < 128) {
                glutBitmapCharacter(
                    GLUT_BITMAP_9_BY_15,
                    static_cast<int>(c)
                );
            }
        }

        return;
    }

    while (*p)
        glyph(utf8_next(p));
}


// ==================================================
// ВСПОМОГАТЕЛЬНЫЕ ФУНКЦИИ
// ==================================================

void rect(
    float x,
    float y,
    float w,
    float h,
    float r,
    float g,
    float b,
    float a
) {

    glColor4f(r, g, b, a);

    glBegin(GL_QUADS);

    glVertex2f(x, y);
    glVertex2f(x + w, y);
    glVertex2f(x + w, y + h);
    glVertex2f(x, y + h);

    glEnd();
}


float clamp01(float x) {

    if (x < 0.0f)
        return 0.0f;

    if (x > 1.0f)
        return 1.0f;

    return x;
}


// ==================================================
// АМПЛИТУДА ВОЛНЫ
// ==================================================

float wave_envelope(float x, const Scene* s) {

    const float left = -s->gap * 0.5f;
    const float right = s->gap * 0.5f;

    if (x < left)
        return s->amplitude;

    if (x <= right) {
        return s->amplitude *
            expf(-(x - left) / s->sigma);
    }

    return s->amplitude *
        expf(-s->gap / s->sigma);
}


// ==================================================
// ПРОЗРАЧНЫЙ 3D-КУБ
// ==================================================

void draw_cube() {

    glDisable(GL_LIGHTING);

    // Сначала рисуем прозрачные стенки.
    // Они не должны записываться в буфер глубины.

    glEnable(GL_BLEND);

    glBlendFunc(
        GL_SRC_ALPHA,
        GL_ONE_MINUS_SRC_ALPHA
    );

    glDepthMask(GL_FALSE);

    glDisable(GL_CULL_FACE);

    // Небольшая прозрачность стенок куба.
    // Это отдельный параметр, не связанный
    // с прозрачностью потенциального барьера.

    glColor4f(
        0.18f,
        0.42f,
        0.75f,
        0.075f
    );

    glBegin(GL_QUADS);

    // ------------------------------------------
    // Передняя стенка
    // ------------------------------------------

    glVertex3f(-CUBE_X, -CUBE_Y, CUBE_Z);
    glVertex3f( CUBE_X, -CUBE_Y, CUBE_Z);
    glVertex3f( CUBE_X,  CUBE_Y, CUBE_Z);
    glVertex3f(-CUBE_X,  CUBE_Y, CUBE_Z);

    // ------------------------------------------
    // Задняя стенка
    // ------------------------------------------

    glVertex3f(-CUBE_X, -CUBE_Y, -CUBE_Z);
    glVertex3f(-CUBE_X,  CUBE_Y, -CUBE_Z);
    glVertex3f( CUBE_X,  CUBE_Y, -CUBE_Z);
    glVertex3f( CUBE_X, -CUBE_Y, -CUBE_Z);

    // ------------------------------------------
    // Левая стенка
    // ------------------------------------------

    glVertex3f(-CUBE_X, -CUBE_Y, -CUBE_Z);
    glVertex3f(-CUBE_X, -CUBE_Y,  CUBE_Z);
    glVertex3f(-CUBE_X,  CUBE_Y,  CUBE_Z);
    glVertex3f(-CUBE_X,  CUBE_Y, -CUBE_Z);

    // ------------------------------------------
    // Правая стенка
    // ------------------------------------------

    glVertex3f(CUBE_X, -CUBE_Y, -CUBE_Z);
    glVertex3f(CUBE_X,  CUBE_Y, -CUBE_Z);
    glVertex3f(CUBE_X,  CUBE_Y,  CUBE_Z);
    glVertex3f(CUBE_X, -CUBE_Y,  CUBE_Z);

    // ------------------------------------------
    // Верхняя стенка
    // ------------------------------------------

    glVertex3f(-CUBE_X, CUBE_Y, -CUBE_Z);
    glVertex3f(-CUBE_X, CUBE_Y,  CUBE_Z);
    glVertex3f( CUBE_X, CUBE_Y,  CUBE_Z);
    glVertex3f( CUBE_X, CUBE_Y, -CUBE_Z);

    // ------------------------------------------
    // Нижняя стенка
    // ------------------------------------------

    glVertex3f(-CUBE_X, -CUBE_Y, -CUBE_Z);
    glVertex3f( CUBE_X, -CUBE_Y, -CUBE_Z);
    glVertex3f( CUBE_X, -CUBE_Y,  CUBE_Z);
    glVertex3f(-CUBE_X, -CUBE_Y,  CUBE_Z);

    glEnd();

    glDepthMask(GL_TRUE);

    glEnable(GL_CULL_FACE);

    glDisable(GL_BLEND);


    // Контур куба рисуем поверх стенок.

    glColor4f(
        0.55f,
        0.72f,
        0.95f,
        0.85f
    );

    glLineWidth(1.4f);

    glPushMatrix();

    glScalef(
        11.8f,
        4.5f,
        3.2f
    );

    glutWireCube(1.0);

    glPopMatrix();
}


// ==================================================
// ПОТЕНЦИАЛЬНЫЙ БАРЬЕР
// ==================================================

void draw_barrier(const Scene* s) {

    const float a = clamp01(s->transparency);

    glEnable(GL_BLEND);

    glBlendFunc(
        GL_SRC_ALPHA,
        GL_ONE_MINUS_SRC_ALPHA
    );

    glDepthMask(GL_FALSE);

    // Прозрачность барьера.
    // Чем больше параметр transparency,
    // тем прозрачнее барьер.

    glColor4f(
        1.0f,
        0.38f,
        0.08f,
        0.85f - 0.72f * a
    );

    glPushMatrix();

    glScalef(
        s->gap,
        4.0f,
        2.8f
    );

    glutSolidCube(1.0);

    glPopMatrix();

    // Контур барьера.

    glColor4f(
        1.0f,
        0.72f,
        0.25f,
        0.9f
    );

    glLineWidth(2.0f);

    glPushMatrix();

    glScalef(
        s->gap,
        4.0f,
        2.8f
    );

    glutWireCube(1.0);

    glPopMatrix();

    glDepthMask(GL_TRUE);

    glDisable(GL_BLEND);
}


// ==================================================
// ИСТОЧНИК ВОЛНЫ
// ==================================================

void draw_source(const Scene* s) {

    if (!s->sourceOn)
        return;

    glEnable(GL_BLEND);

    glBlendFunc(GL_SRC_ALPHA, GL_ONE);

    for (int i = 4; i >= 1; --i) {

        const float radius = 0.18f * i;

        glColor4f(
            0.12f,
            0.68f,
            1.0f,
            0.035f + 0.018f * (5 - i)
        );

        glPushMatrix();

        glTranslatef(-5.35f, 0.0f, 0.0f);

        glutSolidSphere(
            radius,
            18,
            12
        );

        glPopMatrix();
    }

    glColor3f(
        0.75f,
        0.95f,
        1.0f
    );

    glPushMatrix();

    glTranslatef(-5.35f, 0.0f, 0.0f);

    glutSolidSphere(
        0.13f,
        20,
        16
    );

    glPopMatrix();

    glDisable(GL_BLEND);
}


// ==================================================
// ВОЛНОВЫЕ СТРУНЫ
// ==================================================

void draw_strands(const Scene* s) {

    const float k = scene_calc_k(s);
    const float phase = s->time * 3.0f;

    glLineWidth(1.8f);

    for (int n = 0; n < s->strands; ++n) {

        const float y =
            -1.65f +
            (s->strands == 1
                ? 0.0f
                : 3.3f * n / (s->strands - 1));

        const float z =
            -0.95f + 1.9f * ((n % 3) / 2.0f);

        const float taper =
            0.82f + 0.18f * cosf(y * 0.65f);

        glBegin(GL_LINE_STRIP);

        for (int i = 0; i <= 420; ++i) {

            const float x =
                X0 + (X1 - X0) * i / 420.0f;

            const float amp =
                wave_envelope(x, s);

            const float yy =
                y +
                amp * taper *
                sinf(k * x - phase) * 0.72f;

            if (x < -s->gap * 0.5f) {

                glColor3f(
                    0.15f,
                    0.82f,
                    1.0f
                );

            }
            else if (x <= s->gap * 0.5f) {

                glColor3f(
                    1.0f,
                    0.58f,
                    0.13f
                );

            }
            else {

                glColor3f(
                    0.25f,
                    1.0f,
                    0.52f
                );
            }

            glVertex3f(
                x,
                yy,
                z
            );
        }

        glEnd();
    }
}


// ==================================================
// ПОДПИСИ В 3D
// ==================================================

void draw_world_labels() {

    glColor3f(0.45f, 0.88f, 1.0f);

    world_text(
        -4.9f,
        2.0f,
        1.4f,
        "ИСТОЧНИК"
    );

    glColor3f(1.0f, 0.72f, 0.3f);

    world_text(
        -0.65f,
        2.0f,
        1.4f,
        "БАРЬЕР"
    );

    glColor3f(0.45f, 1.0f, 0.62f);

    world_text(
        2.6f,
        2.0f,
        1.4f,
        "ПРОШЕДШАЯ ВОЛНА"
    );
}


// ==================================================
// ПОЛЗУНКИ
// ==================================================

void slider(
    int y,
    const char* label,
    float value,
    float minV,
    float maxV,
    const char* valueText,
    int width
) {

    char buf[256];

    std::snprintf(
        buf,
        sizeof(buf),
        "%s: %s",
        label,
        valueText
    );

    glColor3f(0.91f, 0.94f, 1.0f);

    text(
        18,
        static_cast<float>(y) + 5,
        buf
    );

    const float x0 = 280.0f;
    const float x1 = static_cast<float>(width) - 28.0f;

    rect(
        x0,
        static_cast<float>(y),
        x1 - x0,
        4,
        0.30f,
        0.37f,
        0.48f,
        0.95f
    );

    const float f =
        clamp01((value - minV) / (maxV - minV));

    rect(
        x0,
        static_cast<float>(y),
        (x1 - x0) * f,
        4,
        0.18f,
        0.72f,
        1.0f,
        1.0f
    );

    rect(
        x0 + (x1 - x0) * f - 5,
        static_cast<float>(y) - 5,
        10,
        14,
        0.9f,
        0.96f,
        1.0f,
        1.0f
    );
}

} // namespace


// ==================================================
// ИНИЦИАЛИЗАЦИЯ ШРИФТА
// ==================================================

void renderer_init_font(void) {

    if (FT_Init_FreeType(&ftLibrary))
        return;

    const char* paths[] = {

        "/usr/share/fonts/truetype/dejavu/DejaVuSans.ttf",

        "/usr/share/fonts/truetype/liberation2/LiberationSans-Regular.ttf",

        "/usr/share/fonts/truetype/freefont/FreeSans.ttf"
    };

    for (const char* p : paths) {

        if (FT_New_Face(
                ftLibrary,
                p,
                0,
                &ftFace
            ) == 0) {

            FT_Set_Pixel_Sizes(
                ftFace,
                0,
                15
            );

            fontReady = true;

            break;
        }
    }
}


// ==================================================
// ОСНОВНАЯ 3D-СЦЕНА
// ==================================================

void renderer_draw(const Scene* s) {

    glClear(
        GL_COLOR_BUFFER_BIT |
        GL_DEPTH_BUFFER_BIT
    );

    glMatrixMode(GL_MODELVIEW);

    glLoadIdentity();

    glTranslatef(
        0.0f,
        -0.05f,
        -14.5f
    );

    glRotatef(
        s->rotX,
        1,
        0,
        0
    );

    glRotatef(
        s->rotY,
        0,
        1,
        0
    );

    // Порядок важен:
    // сначала прозрачный куб,
    // затем волновые линии,
    // затем источник и барьер.

    draw_cube();

    draw_strands(s);

    draw_source(s);

    draw_barrier(s);

    draw_world_labels();
}


// ==================================================
// ИНТЕРФЕЙС
// ==================================================

void renderer_draw_overlay(const Scene* s) {

    const int w =
        glutGet(GLUT_WINDOW_WIDTH);

    const int h =
        glutGet(GLUT_WINDOW_HEIGHT);

    glMatrixMode(GL_PROJECTION);

    glPushMatrix();

    glLoadIdentity();

    gluOrtho2D(
        0,
        w,
        0,
        h
    );

    glMatrixMode(GL_MODELVIEW);

    glPushMatrix();

    glLoadIdentity();

    glDisable(GL_DEPTH_TEST);

    glEnable(GL_BLEND);

    glBlendFunc(
        GL_SRC_ALPHA,
        GL_ONE_MINUS_SRC_ALPHA
    );

    rect(
        0,
        static_cast<float>(h) - 310,
        static_cast<float>(w),
        310,
        0.025f,
        0.045f,
        0.085f,
        0.86f
    );

    glColor3f(0.95f, 0.97f, 1.0f);

    text(
        18,
        static_cast<float>(h) - 28,
        "КВАНТОВОЕ ТУННЕЛИРОВАНИЕ — ИНТЕРАКТИВНАЯ 3D-МОДЕЛЬ"
    );

    rect(
        static_cast<float>(w) - 185,
        static_cast<float>(h) - 58,
        165,
        34,
        0.10f,
        0.36f,
        0.62f,
        0.98f
    );

    glColor3f(1, 1, 1);

    text(
        static_cast<float>(w) - 164,
        static_cast<float>(h) - 46,
        s->showTheory ? "ЗАКРЫТЬ ТЕОРИЮ" : "ТЕОРИЯ  [T]"
    );

    char val[128];

    std::snprintf(
        val,
        sizeof(val),
        "%.2f отн.",
        s->amplitude
    );

    slider(
        h - 130,
        "Амплитуда",
        s->amplitude,
        0.1f,
        2.0f,
        val,
        w
    );

    std::snprintf(
        val,
        sizeof(val),
        "%.2f %s",
        scene_display_value(s->gap, s->unitMode),
        scene_unit_name(s->unitMode)
    );

    slider(
        h - 160,
        "Ширина барьера d",
        s->gap,
        0.2f,
        5.0f,
        val,
        w
    );

    std::snprintf(
        val,
        sizeof(val),
        "%.2f %s",
        scene_display_value(s->sigma, s->unitMode),
        scene_unit_name(s->unitMode)
    );

    slider(
        h - 190,
        "Глубина проникновения δ",
        s->sigma,
        0.1f,
        3.0f,
        val,
        w
    );

    std::snprintf(
        val,
        sizeof(val),
        "%d линий",
        s->strands
    );

    slider(
        h - 220,
        "Интенсивность / число струн",
        static_cast<float>(s->strands),
        1,
        24,
        val,
        w
    );

    std::snprintf(
        val,
        sizeof(val),
        "%.0f%%",
        s->transparency * 100.0f
    );

    slider(
        h - 250,
        "Прозрачность барьера",
        s->transparency,
        0,
        1,
        val,
        w
    );

    std::snprintf(
        val,
        sizeof(val),
        "%.3g %s",
        scene_display_value(s->wavelength, s->unitMode),
        scene_unit_name(s->unitMode)
    );

    slider(
        h - 280,
        "Длина волны λ",
        s->wavelength,
        0.1f,
        10.0f,
        val,
        w
    );

    rect(
        18, 18, 172, 30,
        0.08f, 0.30f, 0.48f, 0.95f
    );

    rect(
        205, 18, 190, 30,
        0.08f, 0.30f, 0.48f, 0.95f
    );

    glColor3f(1, 1, 1);

    text(
        28,
        27,
        s->sourceOn
            ? "Источник: ВКЛ [L]"
            : "Источник: ВЫКЛ [L]"
    );

    char unitLine[128];

    std::snprintf(
        unitLine,
        sizeof(unitLine),
        "Единицы: %s [U]",
        scene_unit_name(s->unitMode)
    );

    text(
        215,
        27,
        unitLine
    );

    char info[256];

    std::snprintf(
        info,
        sizeof(info),
        "λ = %.3g %s   |   T ≈ exp(-2d/δ) = %.4f   |   d/λ = %.2f",
        scene_display_value(s->wavelength, s->unitMode),
        scene_unit_name(s->unitMode),
        scene_calc_T(s),
        s->gap / s->wavelength
    );

    glColor3f(0.85f, 0.91f, 1.0f);

    text(
        420,
        27,
        info
    );


    // ------------------------------------------
    // ОКНО ТЕОРИИ
    // ------------------------------------------

    if (s->showTheory) {

        rect(
            35,
            75,
            static_cast<float>(w) - 70,
            static_cast<float>(h) - 360,
            0.025f,
            0.04f,
            0.075f,
            0.97f
        );

        glColor3f(0.55f, 0.86f, 1.0f);

        text(
            58,
            static_cast<float>(h) - 320,
            "ТЕОРИЯ: ЧТО ТАКОЕ КВАНТОВОЕ ТУННЕЛИРОВАНИЕ?"
        );

        const char* lines[] = {

            "1. Частица в квантовой механике описывается волновой функцией ψ. Квадрат её модуля связан с вероятностью обнаружения частицы.",

            "2. На пути частицы находится потенциальный барьер. Если энергия частицы ниже высоты барьера, классически пройти его нельзя.",

            "3. Волновая функция не обрывается на границе: внутри барьера она обычно экспоненциально затухает, но может сохраниться за ним.",

            "4. Поэтому существует ненулевая вероятность обнаружить частицу по другую сторону — это и есть туннелирование.",

            "5. Чем шире/выше барьер, тем обычно меньше вероятность прохождения. Чем больше глубина проникновения, тем медленнее затухание.",

            "ФОРМУЛЫ УПРОЩЁННОЙ МОДЕЛИ:",

            "Амплитуда внутри: A(x) = A₀ · exp(-x/δ).   Оценка прохождения: T ≈ exp(-2d/δ).",

            "Величины: λ — длина волны; d — ширина барьера; δ — характерная глубина затухания; A₀ — начальная амплитуда.",

            "ДЛИНЫ ВОЛН И МАСШТАБЫ:",

            "Универсального минимального или максимального значения λ для туннелирования нет: длина волны зависит от частицы и её импульса.",

            "Для электронов в твёрдых телах характерны масштабы порядка долей нанометра — нескольких нанометров; конкретное значение зависит от энергии.",

            "В модели λ можно менять от 0,1 до 10 нм. Это диапазон визуализации, а не физический предел природы.",

            "Единицы: 1 нм = 10⁻⁹ м; 1 мкм = 1000 нм; 1 Å = 0,1 нм. Переключатель меняет подписи, а не саму геометрию.",

            "ВАЖНО: линии — наглядное изображение волновой функции, а не буквальные нити в пространстве. Это качественная модель.",

            "В ней не решается полностью уравнение Шрёдингера и не учитываются точные коэффициенты отражения/прохождения для заданного потенциала.",

            "Управление: щёлкайте по ползункам; L — источник; U — единицы; T — открыть/закрыть эту теорию; стрелки — вращение; R — авто-вращение."
        };

        float yy =
            static_cast<float>(h) - 350;

        for (size_t i = 0;
             i < sizeof(lines) / sizeof(lines[0]);
             ++i) {

            if (i == 5 || i == 8) {
                glColor3f(1.0f, 0.76f, 0.34f);
            }
            else {
                glColor3f(0.91f, 0.94f, 1.0f);
            }

            text(
                58,
                yy,
                lines[i]
            );

            yy -= 25.0f;
        }
    }

    glDisable(GL_BLEND);

    glEnable(GL_DEPTH_TEST);

    glPopMatrix();

    glMatrixMode(GL_PROJECTION);

    glPopMatrix();

    glMatrixMode(GL_MODELVIEW);
}


// ==================================================
// ИЗМЕНЕНИЕ РАЗМЕРА ОКНА
// ==================================================

void renderer_reshape(int w, int h) {

    if (h < 1)
        h = 1;

    glViewport(
        0,
        0,
        w,
        h
    );

    glMatrixMode(GL_PROJECTION);

    glLoadIdentity();

    gluPerspective(
        43.0,
        (double)w / (double)h,
        0.1,
        100.0
    );

    glMatrixMode(GL_MODELVIEW);

    glEnable(GL_DEPTH_TEST);

    glClearColor(
        0.018f,
        0.025f,
        0.055f,
        1.0f
    );
}
