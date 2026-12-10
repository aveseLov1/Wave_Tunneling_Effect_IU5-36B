
#include "renderer.h"
#include "common.h"

#include <GL/glut.h>

#include <cmath>
#include <cstdio>
#include <cstring>
#include <string>
#include <vector>

#include <ft2build.h>
#include FT_FREETYPE_H

namespace {

const float X_MIN = -6.0f;
const float X_MAX =  6.0f;

const float Y_MIN = -2.2f;
const float Y_MAX =  2.2f;

const float WAVE_AMP = 0.65f;

FT_Library fontLibrary = nullptr;
FT_Face fontFace = nullptr;

bool fontReady = false;


// --------------------------------------------------
// Амплитуда волны в зависимости от координаты X
// --------------------------------------------------

float amplitude_at(float x, const Scene* s) {
    const float left = -s->gap * 0.5f;
    const float right = s->gap * 0.5f;

    if (x < left)
        return WAVE_AMP;

    if (x <= right)
        return WAVE_AMP * expf(-(x - left) / s->sigma);

    return WAVE_AMP * expf(-s->gap / s->sigma);
}


// --------------------------------------------------
// Преобразование UTF-8 в Unicode
// --------------------------------------------------

unsigned int next_utf8_codepoint(
    const unsigned char*& p
) {
    if (*p == 0)
        return 0;

    unsigned int cp = 0;

    if (*p < 0x80) {
        cp = *p;
        ++p;
    }
    else if ((*p & 0xE0) == 0xC0 && p[1]) {
        cp = ((*p & 0x1F) << 6)
           | (p[1] & 0x3F);

        p += 2;
    }
    else if ((*p & 0xF0) == 0xE0 && p[1] && p[2]) {
        cp = ((*p & 0x0F) << 12)
           | ((p[1] & 0x3F) << 6)
           | (p[2] & 0x3F);

        p += 3;
    }
    else if ((*p & 0xF8) == 0xF0 &&
             p[1] && p[2] && p[3]) {

        cp = ((*p & 0x07) << 18)
           | ((p[1] & 0x3F) << 12)
           | ((p[2] & 0x3F) << 6)
           | (p[3] & 0x3F);

        p += 4;
    }
    else {
        ++p;
    }

    return cp;
}


// --------------------------------------------------
// Отрисовка одного символа через FreeType
// --------------------------------------------------

void draw_glyph(unsigned int codepoint) {

    if (!fontReady)
        return;

    if (FT_Load_Char(
            fontFace,
            codepoint,
            FT_LOAD_RENDER
        ) != 0) {
        return;
    }

    const FT_GlyphSlot glyph = fontFace->glyph;
    const FT_Bitmap& bm = glyph->bitmap;

    const int width = static_cast<int>(bm.width);
    const int rows = static_cast<int>(bm.rows);

    const float advance =
        static_cast<float>(glyph->advance.x) / 64.0f;

    // Пробелы и пустые символы:
    // просто перемещаем позицию следующего символа.

    if (width <= 0 || rows <= 0) {
        glBitmap(
            0, 0,
            0.0f, 0.0f,
            advance, 0.0f,
            nullptr
        );

        return;
    }

    // Размер одной строки в битах.
    const int stride = (width + 7) / 8;

    std::vector<GLubyte> bitmap(
        static_cast<size_t>(stride * rows),
        0
    );

    const int pitch = bm.pitch;
    const int absPitch = std::abs(pitch);

    // Переводим изображение FreeType
    // в формат однобитного изображения OpenGL.

    for (int row = 0; row < rows; ++row) {

        const int sourceRow =
            pitch >= 0 ? row : rows - 1 - row;

        const unsigned char* source =
            bm.buffer + sourceRow * absPitch;

        const int destinationRow = rows - 1 - row;

        for (int col = 0; col < width; ++col) {

            unsigned char value = 0;

            if (bm.pixel_mode == FT_PIXEL_MODE_GRAY) {
                value = source[col];
            }
            else if (bm.pixel_mode == FT_PIXEL_MODE_MONO) {
                value = (source[col / 8] &
                    (0x80 >> (col % 8))) ? 255 : 0;
            }

            // Порог яркости символа.
            if (value > 80) {

                const size_t index =
                    static_cast<size_t>(
                        destinationRow * stride + col / 8
                    );

                bitmap[index] |=
                    static_cast<GLubyte>(
                        0x80 >> (col % 8)
                    );
            }
        }
    }

    // Важно для правильного чтения битового изображения.
    glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
    glPixelStorei(GL_UNPACK_LSB_FIRST, GL_FALSE);

    // Корректируем положение символа относительно
    // базовой линии текста.

    const GLfloat xOrigin =
        -static_cast<GLfloat>(glyph->bitmap_left);

    const GLfloat yOrigin =
        static_cast<GLfloat>(
            rows - glyph->bitmap_top
        );

    glBitmap(
        width,
        rows,
        xOrigin,
        yOrigin,
        advance,
        0.0f,
        bitmap.data()
    );
}


// --------------------------------------------------
// Универсальная отрисовка UTF-8 текста
// --------------------------------------------------

void draw_utf8_text(const char* str) {

    if (!str)
        return;

    if (!fontReady) {

        // Резервный вариант без поддержки кириллицы.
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

    while (*p) {

        const unsigned int codepoint =
            next_utf8_codepoint(p);

        if (codepoint == 0)
            break;

        draw_glyph(codepoint);
    }
}


// --------------------------------------------------
// Текст в 2D
// --------------------------------------------------

void draw_text(float x, float y, const char* str) {

    glRasterPos2f(x, y);

    draw_utf8_text(str);
}


// --------------------------------------------------
// Текст в 3D
// --------------------------------------------------

void draw_text_3d(
    float x,
    float y,
    float z,
    const char* str
) {

    glRasterPos3f(x, y, z);

    draw_utf8_text(str);
}


// --------------------------------------------------
// Отрисовка потенциального барьера
// --------------------------------------------------

void draw_barrier(const Scene* s) {

    const float width = s->gap;

    glEnable(GL_BLEND);

    glBlendFunc(
        GL_SRC_ALPHA,
        GL_ONE_MINUS_SRC_ALPHA
    );

    glColor4f(
        1.0f,
        0.48f,
        0.08f,
        0.22f
    );

    glPushMatrix();

    glScalef(
        width,
        4.2f,
        1.2f
    );

    glutSolidCube(1.0);

    glPopMatrix();

    glDisable(GL_BLEND);

    // Контур барьера.

    glColor3f(
        1.0f,
        0.62f,
        0.18f
    );

    glLineWidth(2.0f);

    glBegin(GL_LINE_LOOP);

    glVertex3f(-width / 2, Y_MIN, -0.02f);
    glVertex3f( width / 2, Y_MIN, -0.02f);
    glVertex3f( width / 2, Y_MAX, -0.02f);
    glVertex3f(-width / 2, Y_MAX, -0.02f);

    glEnd();
}


// --------------------------------------------------
// Отрисовка поверхности волны
// --------------------------------------------------

void draw_wave_surface(const Scene* s) {

    const int nx = 260;
    const int ny = 36;

    const float k = scene_calc_k(s);

    const float phase = s->time * 3.0f;

    const float dx =
        (X_MAX - X_MIN) / nx;

    const float dy =
        (Y_MAX - Y_MIN) / ny;

    glEnable(GL_BLEND);

    glBlendFunc(
        GL_SRC_ALPHA,
        GL_ONE_MINUS_SRC_ALPHA
    );

    glDisable(GL_CULL_FACE);

    for (int i = 0; i < nx; ++i) {

        const float x0 = X_MIN + i * dx;
        const float x1 = x0 + dx;

        const float a0 = amplitude_at(x0, s);
        const float a1 = amplitude_at(x1, s);

        const float xm = 0.5f * (x0 + x1);

        const float left = -s->gap * 0.5f;
        const float right = s->gap * 0.5f;

        // Цвет зависит от области распространения волны.

        if (xm < left) {

            // Падающая волна.
            glColor4f(
                0.10f,
                0.78f,
                1.0f,
                0.92f
            );

        }
        else if (xm <= right) {

            // Волна внутри барьера.
            glColor4f(
                1.0f,
                0.58f,
                0.12f,
                0.95f
            );

        }
        else {

            // Прошедшая волна.
            glColor4f(
                0.20f,
                1.0f,
                0.48f,
                0.92f
            );
        }

        glBegin(GL_QUAD_STRIP);

        for (int j = 0; j <= ny; ++j) {

            const float y = Y_MIN + j * dy;

            const float taper =
                0.88f + 0.12f * cosf(y * 0.7f);

            const float z0 =
                a0 * taper * sinf(k * x0 - phase);

            const float z1 =
                a1 * taper * sinf(k * x1 - phase);

            glVertex3f(x0, y, z0);
            glVertex3f(x1, y, z1);
        }

        glEnd();
    }

    glDisable(GL_BLEND);

    // Центральная ось и вспомогательные линии.

    glColor3f(
        0.28f,
        0.34f,
        0.43f
    );

    glLineWidth(1.0f);

    glBegin(GL_LINES);

    glVertex3f(X_MIN, 0, 0);
    glVertex3f(X_MAX, 0, 0);

    for (int i = -5; i <= 5; ++i) {

        glVertex3f(
            static_cast<float>(i),
            Y_MIN,
            0
        );

        glVertex3f(
            static_cast<float>(i),
            Y_MAX,
            0
        );
    }

    glEnd();
}


// --------------------------------------------------
// Маркер глубины проникновения
// --------------------------------------------------

void draw_penetration_marker(const Scene* s) {

    const float left = -s->gap * 0.5f;

    const float x = left + s->sigma;

    glColor3f(
        1.0f,
        0.9f,
        0.2f
    );

    glLineWidth(3.0f);

    glBegin(GL_LINES);

    glVertex3f(left, 0.0f, 0.9f);
    glVertex3f(x, 0.0f, 0.9f);

    glVertex3f(x, -0.18f, 0.9f);
    glVertex3f(x, 0.18f, 0.9f);

    glEnd();
}

} // namespace


// ==================================================
// ИНИЦИАЛИЗАЦИЯ ШРИФТА
// ==================================================

void renderer_init_font(void) {

    if (FT_Init_FreeType(&fontLibrary) != 0) {

        std::fprintf(
            stderr,
            "Ошибка инициализации FreeType.\n"
        );

        return;
    }

    const char* candidates[] = {

        "/usr/share/fonts/truetype/dejavu/DejaVuSans.ttf",

        "/usr/share/fonts/truetype/liberation2/LiberationSans-Regular.ttf",

        "/usr/share/fonts/truetype/freefont/FreeSans.ttf"

    };

    for (const char* path : candidates) {

        if (FT_New_Face(
                fontLibrary,
                path,
                0,
                &fontFace
            ) == 0) {

            FT_Set_Pixel_Sizes(
                fontFace,
                0,
                15
            );

            fontReady = true;

            break;
        }
    }

    if (!fontReady) {

        std::fprintf(
            stderr,
            "Не найден шрифт с поддержкой кириллицы.\n"
            "Установите fonts-dejavu-core.\n"
        );
    }
}


// ==================================================
// ОТРИСОВКА ОСНОВНОЙ 3D-СЦЕНЫ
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
        -0.15f,
        -13.5f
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

    draw_wave_surface(s);

    draw_barrier(s);

    draw_penetration_marker(s);

    // Подпись падающей волны.

    glColor3f(
        0.35f,
        0.85f,
        1.0f
    );

    draw_text_3d(
        -5.3f,
        2.45f,
        0.15f,
        "ПАДАЮЩАЯ ВОЛНА"
    );

    // Подпись барьера.

    glColor3f(
        1.0f,
        0.65f,
        0.2f
    );

    draw_text_3d(
        -0.65f,
        2.45f,
        0.15f,
        "БАРЬЕР"
    );

    // Подпись прошедшей волны.

    glColor3f(
        0.3f,
        1.0f,
        0.55f
    );

    draw_text_3d(
        2.7f,
        2.45f,
        0.15f,
        "ПРОШЕДШАЯ ВОЛНА"
    );
}


// ==================================================
// ОТРИСОВКА ИНФОРМАЦИИ ПОВЕРХ 3D-СЦЕНЫ
// ==================================================

void renderer_draw_overlay(const Scene* s) {

    glMatrixMode(GL_PROJECTION);

    glPushMatrix();

    glLoadIdentity();

    gluOrtho2D(
        0,
        glutGet(GLUT_WINDOW_WIDTH),
        0,
        glutGet(GLUT_WINDOW_HEIGHT)
    );

    glMatrixMode(GL_MODELVIEW);

    glPushMatrix();

    glLoadIdentity();

    glDisable(GL_DEPTH_TEST);

    const float transmission =
        scene_calc_T(s);

    const float h =
        static_cast<float>(
            glutGet(GLUT_WINDOW_HEIGHT)
        );

    char line[320];

    glColor3f(1, 1, 1);

    // Заголовок.

    std::snprintf(
        line,
        sizeof(line),
        "ВОЛНОВОЕ ТУННЕЛИРОВАНИЕ | ТРЁХМЕРНАЯ МОДЕЛЬ"
    );

    draw_text(
        18,
        h - 28,
        line
    );

    // Параметры модели.

    std::snprintf(
        line,
        sizeof(line),
        "Ширина барьера d = %.2f    Глубина проникновения δ = %.2f    Длина волны λ = %.2f",
        s->gap,
        s->sigma,
        s->wavelength
    );

    draw_text(
        18,
        h - 50,
        line
    );

    // Амплитуда на выходе.

    std::snprintf(
        line,
        sizeof(line),
        "Амплитуда на выходе A/A₀ = exp(-d/δ) = %.4f",
        expf(-s->gap / s->sigma)
    );

    draw_text(
        18,
        h - 72,
        line
    );

    // Коэффициент прохождения.

    std::snprintf(
        line,
        sizeof(line),
        "Коэффициент прохождения T = exp(-2d/δ) = %.4f (%.1f%%)",
        transmission,
        transmission * 100.0f
    );

    draw_text(
        18,
        h - 94,
        line
    );

    // Управление.

    draw_text(
        18,
        22,
        "D/d — ширина барьера   S/s — глубина проникновения   W/w — длина волны   Стрелки — вращение   R — авто-вращение   ESC — выход"
    );

    glPopMatrix();

    glMatrixMode(GL_PROJECTION);

    glPopMatrix();

    glMatrixMode(GL_MODELVIEW);

    glEnable(GL_DEPTH_TEST);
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
        45.0,
        (double)w / (double)h,
        0.1,
        100.0
    );

    glMatrixMode(GL_MODELVIEW);

    glEnable(GL_DEPTH_TEST);

    glEnable(GL_BLEND);

    glBlendFunc(
        GL_SRC_ALPHA,
        GL_ONE_MINUS_SRC_ALPHA
    );

    glClearColor(
        0.035f,
        0.045f,
        0.09f,
        1.0f
    );
}
