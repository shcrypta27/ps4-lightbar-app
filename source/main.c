/* Lightbar Studio (shcrypta) - PS4 Application */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include <math.h>
#include <unistd.h>
#include <sys/stat.h>
#include <SDL.h>
#include <orbis/libkernel.h>
#include <orbis/Pad.h>
#include <orbis/UserService.h>
#include <orbis/SystemService.h>

#define DATA_DIR    "/data/GoldHEN"
#define CONFIG_PATH "/data/GoldHEN/lightbar_config.ini"
#define CONFIG_TMP  "/data/GoldHEN/lightbar_config.tmp"
#define LOCK_PATH   "/data/GoldHEN/lightbar_app.lock"

#define SCREEN_W 1920
#define SCREEN_H 1080
#define PAL_X 1100
#define PAL_Y 190
#define PAL_W 720
#define PAL_H 360

enum {
    MODE_OFF = 0,
    MODE_SOLID,
    MODE_RAINBOW,
    MODE_WAVE_RAINBOW,
    MODE_PRISM_SHIFT,
    MODE_BREATHING,
    MODE_PULSE,
    MODE_POLICE,
    MODE_MAX
};

typedef struct {
    int mode, r, g, b, speed, brightness;
} Config;

typedef struct {
    char ch;
    uint8_t row[7];
} Glyph;

static const Glyph FONT[] = {
    {'0', {0x0E, 0x11, 0x13, 0x15, 0x19, 0x11, 0x0E}},
    {'1', {0x04, 0x0C, 0x04, 0x04, 0x04, 0x04, 0x0E}},
    {'2', {0x0E, 0x11, 0x01, 0x02, 0x04, 0x08, 0x1F}},
    {'3', {0x1F, 0x02, 0x04, 0x02, 0x01, 0x11, 0x0E}},
    {'4', {0x02, 0x06, 0x0A, 0x12, 0x1F, 0x02, 0x02}},
    {'5', {0x1F, 0x10, 0x1E, 0x01, 0x01, 0x11, 0x0E}},
    {'6', {0x06, 0x08, 0x10, 0x1E, 0x11, 0x11, 0x0E}},
    {'7', {0x1F, 0x01, 0x02, 0x04, 0x08, 0x08, 0x08}},
    {'8', {0x0E, 0x11, 0x11, 0x0E, 0x11, 0x11, 0x0E}},
    {'9', {0x0E, 0x11, 0x11, 0x0F, 0x01, 0x02, 0x0C}},
    {'A', {0x0E, 0x11, 0x11, 0x1F, 0x11, 0x11, 0x11}},
    {'B', {0x1E, 0x11, 0x11, 0x1E, 0x11, 0x11, 0x1E}},
    {'C', {0x0E, 0x11, 0x10, 0x10, 0x10, 0x11, 0x0E}},
    {'D', {0x1C, 0x12, 0x11, 0x11, 0x11, 0x12, 0x1C}},
    {'E', {0x1F, 0x10, 0x10, 0x1E, 0x10, 0x10, 0x1F}},
    {'F', {0x1F, 0x10, 0x10, 0x1E, 0x10, 0x10, 0x10}},
    {'G', {0x0E, 0x11, 0x10, 0x17, 0x11, 0x11, 0x0F}},
    {'H', {0x11, 0x11, 0x11, 0x1F, 0x11, 0x11, 0x11}},
    {'I', {0x0E, 0x04, 0x04, 0x04, 0x04, 0x04, 0x0E}},
    {'J', {0x07, 0x02, 0x02, 0x02, 0x02, 0x12, 0x0C}},
    {'K', {0x11, 0x12, 0x14, 0x18, 0x14, 0x12, 0x11}},
    {'L', {0x10, 0x10, 0x10, 0x10, 0x10, 0x10, 0x1F}},
    {'M', {0x11, 0x1B, 0x15, 0x15, 0x11, 0x11, 0x11}},
    {'N', {0x11, 0x11, 0x19, 0x15, 0x13, 0x11, 0x11}},
    {'O', {0x0E, 0x11, 0x11, 0x11, 0x11, 0x11, 0x0E}},
    {'P', {0x1E, 0x11, 0x11, 0x1E, 0x10, 0x10, 0x10}},
    {'Q', {0x0E, 0x11, 0x11, 0x11, 0x15, 0x12, 0x0D}},
    {'R', {0x1E, 0x11, 0x11, 0x1E, 0x14, 0x12, 0x11}},
    {'S', {0x0F, 0x10, 0x10, 0x0E, 0x01, 0x01, 0x1E}},
    {'T', {0x1F, 0x04, 0x04, 0x04, 0x04, 0x04, 0x04}},
    {'U', {0x11, 0x11, 0x11, 0x11, 0x11, 0x11, 0x0E}},
    {'V', {0x11, 0x11, 0x11, 0x11, 0x11, 0x0A, 0x04}},
    {'W', {0x11, 0x11, 0x11, 0x15, 0x15, 0x15, 0x0A}},
    {'X', {0x11, 0x11, 0x0A, 0x04, 0x0A, 0x11, 0x11}},
    {'Y', {0x11, 0x11, 0x11, 0x0A, 0x04, 0x04, 0x04}},
    {'Z', {0x1F, 0x01, 0x02, 0x04, 0x08, 0x10, 0x1F}},
    {':', {0x00, 0x0C, 0x0C, 0x00, 0x0C, 0x0C, 0x00}},
    {'-', {0x00, 0x00, 0x00, 0x1F, 0x00, 0x00, 0x00}},
    {'+', {0x00, 0x04, 0x04, 0x1F, 0x04, 0x04, 0x00}},
    {'/', {0x00, 0x01, 0x02, 0x04, 0x08, 0x10, 0x00}},
    {'(', {0x02, 0x04, 0x08, 0x08, 0x08, 0x04, 0x02}},
    {')', {0x08, 0x04, 0x02, 0x02, 0x02, 0x04, 0x08}},
    {'!', {0x04, 0x04, 0x04, 0x04, 0x04, 0x00, 0x04}},
    {'<', {0x02, 0x04, 0x08, 0x10, 0x08, 0x04, 0x02}},
    {'>', {0x08, 0x04, 0x02, 0x01, 0x02, 0x04, 0x08}},
    {'%', {0x18, 0x19, 0x02, 0x04, 0x08, 0x13, 0x03}},
    {'.', {0x00, 0x00, 0x00, 0x00, 0x00, 0x0C, 0x0C}}
};

static const SDL_Color CYAN = {0, 240, 255, 255};
static const SDL_Color PURPLE = {138, 43, 226, 255};
static const SDL_Color WHITE = {235, 240, 255, 255};
static const SDL_Color GREY = {130, 140, 170, 255};
static const SDL_Color PANEL = {18, 21, 36, 255};

static const char *MODE_NAMES[8] = {
    "NEURAL SOLID", "CYBER RAINBOW", "WAVE RAINBOW", "PRISM SHIFT",
    "AI BREATHING", "QUANTUM PULSE", "POLICE STROBE", "OFFLINE"
};
static const int MODE_VALUES[8] = {
    MODE_SOLID, MODE_RAINBOW, MODE_WAVE_RAINBOW, MODE_PRISM_SHIFT,
    MODE_BREATHING, MODE_PULSE, MODE_POLICE, MODE_OFF
};

static const char *PRESET_NAMES[6] = {"CYBER CYAN", "NEON VIOLET", "PLASMA PINK", "MATRIX GREEN", "SOLAR AMBER", "PURE CORE"};
static const uint8_t PRESETS[6][3] = {{0, 240, 255}, {138, 43, 226}, {255, 20, 147}, {0, 255, 65}, {255, 160, 0}, {255, 255, 255}};

static Config g_cfg = { MODE_SOLID, 0, 240, 255, 5, 100 };
static uint32_t g_color;
static OrbisPthreadMutex g_mutex;
static int g_running = 1;
static int32_t g_pad = -1;
static int clampi(int v, int lo, int hi) {
    return v < lo ? lo : (v > hi ? hi : v);
}

static void config_load(void) {
    FILE *f = fopen(CONFIG_PATH, "r");
    if (!f) return;
    char line[64];
    while (fgets(line, sizeof(line), f)) {
        int v;
        if (sscanf(line, "mode=%d", &v) == 1) g_cfg.mode = clampi(v, MODE_OFF, MODE_MAX - 1);
        else if (sscanf(line, "r=%d", &v) == 1) g_cfg.r = clampi(v, 0, 255);
        else if (sscanf(line, "g=%d", &v) == 1) g_cfg.g = clampi(v, 0, 255);
        else if (sscanf(line, "b=%d", &v) == 1) g_cfg.b = clampi(v, 0, 255);
        else if (sscanf(line, "speed=%d", &v) == 1) g_cfg.speed = clampi(v, 1, 10);
        else if (sscanf(line, "brightness=%d", &v) == 1) g_cfg.brightness = clampi(v, 5, 100);
    }
    fclose(f);
}

static int config_save(const Config *c) {
    FILE *f = fopen(CONFIG_TMP, "w");
    if (!f) return 0;
    int ok = fprintf(f, "mode=%d\nr=%d\ng=%d\nb=%d\nspeed=%d\nbrightness=%d\n",
                     c->mode, c->r, c->g, c->b, c->speed, c->brightness) > 0;
    if (fclose(f) != 0) ok = 0;
    if (ok && rename(CONFIG_TMP, CONFIG_PATH) != 0) ok = 0;
    return ok;
}

static void lock_write(unsigned long beat) {
    FILE *f = fopen(LOCK_PATH, "w");
    if (f) {
        fprintf(f, "%lu\n", beat);
        fclose(f);
    }
}

static void hue_to_rgb(int hue, int *r, int *g, int *b) {
    hue = ((hue % 1536) + 1536) % 1536;
    int region = hue / 256;
    int x = hue % 256;
    switch (region) {
        case 0:  *r = 255;     *g = x;       *b = 0;       break;
        case 1:  *r = 255 - x; *g = 255;     *b = 0;       break;
        case 2:  *r = 0;       *g = 255;     *b = x;       break;
        case 3:  *r = 0;       *g = 255 - x; *b = 255;     break;
        case 4:  *r = x;       *g = 0;       *b = 255;     break;
        default: *r = 255;     *g = 0;       *b = 255 - x; break;
    }
}

static uint32_t effect_color(const Config *c, uint64_t us) {
    if (c->mode == MODE_OFF) return 0;
    int r = c->r, g = c->g, b = c->b;
    double sec = (double)us / 1000000.0;
    double spd = 0.45 + (double)c->speed * 0.35;
    double mult = 1.0;

    if (c->mode == MODE_RAINBOW) {
        int hue = (int)fmod(sec * spd * 320.0, 1536.0);
        hue_to_rgb(hue, &r, &g, &b);
    } else if (c->mode == MODE_WAVE_RAINBOW) {
        double phase = sec * spd * 1.4;
        int hue = (int)fmod(phase * 512.0 + sin(phase * 3.14159) * 180.0, 1536.0);
        hue_to_rgb(hue, &r, &g, &b);
        mult = 0.25 + 0.75 * ((sin(phase * 6.28318) + 1.0) * 0.5);
    } else if (c->mode == MODE_PRISM_SHIFT) {
        int step = (int)(sec * spd * 3.2) % 6;
        hue_to_rgb(step * 256, &r, &g, &b);
    } else if (c->mode == MODE_BREATHING) {
        double wave = (sin(sec * spd * 2.4) + 1.0) * 0.5;
        mult = 0.08 + 0.92 * (wave * wave);
    } else if (c->mode == MODE_PULSE) {
        double cyc = fmod(sec * spd * 0.9, 1.0);
        if (cyc < 0.16) {
            mult = 0.10 + 0.90 * sin((cyc / 0.16) * 3.14159);
        } else if (cyc >= 0.24 && cyc < 0.40) {
            mult = 0.10 + 0.90 * sin(((cyc - 0.24) / 0.16) * 3.14159);
        } else {
            mult = 0.08;
        }
    } else if (c->mode == MODE_POLICE) {
        int flash = (int)(sec * spd * 7.0) % 4;
        if (flash == 0) { r = 255; g = 0; b = 0; }
        else if (flash == 2) { r = 0; g = 40; b = 255; }
        else { r = 10; g = 0; b = 20; }
    }

    double bright = ((double)c->brightness / 100.0) * mult;
    r = clampi((int)(r * bright), 0, 255);
    g = clampi((int)(g * bright), 0, 255);
    b = clampi((int)(b * bright), 0, 255);

    if (r + g + b < 15) {
        if (c->r >= c->g && c->r >= c->b) r = 12;
        else if (c->g >= c->r && c->g >= c->b) g = 12;
        else b = 12;
    }
    return (uint32_t)r | ((uint32_t)g << 8) | ((uint32_t)b << 16);
}

static void *led_thread(void *arg) {
    (void)arg;
    int was_off = 0;
    while (__atomic_load_n(&g_running, __ATOMIC_ACQUIRE)) {
        scePthreadMutexLock(&g_mutex);
        Config c = g_cfg;
        scePthreadMutexUnlock(&g_mutex);

        uint32_t v = effect_color(&c, sceKernelGetProcessTime());

        scePthreadMutexLock(&g_mutex);
        g_color = v;
        scePthreadMutexUnlock(&g_mutex);

        if (g_pad >= 0) {
            if (c.mode == MODE_OFF) {
                if (!was_off) {
                    scePadResetLightBar(g_pad);
                    was_off = 1;
                }
            } else {
                was_off = 0;
                OrbisPadColor color = { (uint8_t)v, (uint8_t)(v >> 8), (uint8_t)(v >> 16), 255 };
                scePadSetLightBar(g_pad, &color);
            }
        }
        sceKernelUsleep(4000);
    }
    return NULL;
}
static void fill(SDL_Renderer *ren, int x, int y, int w, int h, SDL_Color c) {
    SDL_Rect rc = {x, y, w, h};
    SDL_SetRenderDrawColor(ren, c.r, c.g, c.b, 255);
    SDL_RenderFillRect(ren, &rc);
}

static void frame_rect(SDL_Renderer *ren, int x, int y, int w, int h, int t, SDL_Color c) {
    fill(ren, x, y, w, t, c);
    fill(ren, x, y + h - t, w, t, c);
    fill(ren, x, y + t, t, h - 2 * t, c);
    fill(ren, x + w - t, y + t, t, h - 2 * t, c);
}

static void text(SDL_Renderer *ren, int x, int y, int s, SDL_Color c, const char *str) {
    for (; *str; str++, x += 6 * s) {
        for (size_t i = 0; i < sizeof(FONT) / sizeof(FONT[0]); i++) {
            if (FONT[i].ch != *str) continue;
            for (int row = 0; row < 7; row++) {
                for (int col = 0; col < 5; col++) {
                    if (FONT[i].row[row] & (0x10 >> col)) fill(ren, x + col * s, y + row * s, s, s, c);
                }
            }
            break;
        }
    }
}

static void text_center(SDL_Renderer *ren, int cx, int y, int s, SDL_Color c, const char *str) {
    text(ren, cx - ((int)strlen(str) * 6 - 1) * s / 2, y, s, c, str);
}

static int inside(int px, int py, int x, int y, int w, int h) {
    return px >= x && px < x + w && py >= y && py < y + h;
}

static void palette_color(int x, int y, int *r, int *g, int *b) {
    hue_to_rgb(x * 1536 / PAL_W, r, g, b);
    int sat = 255 - y * 255 / (PAL_H - 1);
    *r = 255 - (255 - *r) * sat / 255;
    *g = 255 - (255 - *g) * sat / 255;
    *b = 255 - (255 - *b) * sat / 255;
}

static SDL_Texture *build_palette_texture(SDL_Renderer *ren) {
    SDL_Surface *s = SDL_CreateRGBSurface(0, PAL_W, PAL_H, 32, 0, 0, 0, 0);
    if (!s) return NULL;
    for (int y = 0; y < PAL_H; y++) {
        uint32_t *line = (uint32_t *)((uint8_t *)s->pixels + y * s->pitch);
        for (int x = 0; x < PAL_W; x++) {
            int r, g, b;
            palette_color(x, y, &r, &g, &b);
            line[x] = SDL_MapRGB(s->format, (uint8_t)r, (uint8_t)g, (uint8_t)b);
        }
    }
    SDL_Texture *tex = SDL_CreateTextureFromSurface(ren, s);
    SDL_FreeSurface(s);
    return tex;
}

static void draw_slider(SDL_Renderer *ren, int y, const char *name, int value, int lo, int hi, const char *unit) {
    char buf[48];
    snprintf(buf, sizeof(buf), "%s: %d%s", name, value, unit);
    text(ren, 100, y - 36, 3, WHITE, buf);
    fill(ren, 100, y, 800, 24, PANEL);
    int w = (value - lo) * 800 / (hi - lo);
    fill(ren, 100, y, w, 24, PURPLE);
    fill(ren, 100 + w - 8, y - 7, 16, 38, CYAN);
}

static void draw_ui(SDL_Renderer *ren, SDL_Texture *pal_tex, const Config *c, uint32_t color, int saved, int failed) {
    SDL_Color bg = {10, 12, 20, 255};
    fill(ren, 0, 0, SCREEN_W, SCREEN_H, bg);
    fill(ren, 0, 100, SCREEN_W, 3, CYAN);
    fill(ren, 0, 106, SCREEN_W, 2, PURPLE);
    fill(ren, 0, 940, SCREEN_W, 2, PURPLE);
    text_center(ren, SCREEN_W / 2, 32, 7, CYAN, "LIGHTBAR STUDIO (SHCRYPTA)");
    text(ren, 100, 136, 3, GREY, "LIVE LIGHTBAR PREVIEW");
    text(ren, PAL_X, 136, 3, GREY, "SPECTRUM MATRIX");
    text(ren, PAL_X, 590, 3, GREY, "QUICK COLOR PRESETS");
    text(ren, 100, 960, 2, GREY, "L3 / D-PAD: MOVE   X: CLICK   O: SAVE + EXIT");

    SDL_Color led = {(uint8_t)color, (uint8_t)(color >> 8), (uint8_t)(color >> 16), 255};
    if (c->mode == MODE_OFF) led = PANEL;
    SDL_Color glow = { (uint8_t)(led.r / 3), (uint8_t)(led.g / 3), (uint8_t)(led.b / 3), 255 };
    fill(ren, 90, 168, 820, 88, glow);
    fill(ren, 100, 176, 800, 72, led);

    for (int i = 0; i < 8; i++) {
        int x = 100 + (i % 2) * 410;
        int y = 278 + (i / 2) * 84;
        int on = c->mode == MODE_VALUES[i];
        fill(ren, x, y, 390, 68, PANEL);
        frame_rect(ren, x, y, 390, 68, on ? 5 : 2, on ? CYAN : PURPLE);
        text_center(ren, x + 195, y + 23, 3, on ? CYAN : WHITE, MODE_NAMES[i]);
    }

    draw_slider(ren, 675, "SPEED", c->speed, 1, 10, "");
    draw_slider(ren, 795, "BRIGHTNESS", c->brightness, 5, 100, "%");

    if (pal_tex) {
        SDL_Rect dst = { PAL_X, PAL_Y, PAL_W, PAL_H };
        SDL_RenderCopy(ren, pal_tex, NULL, &dst);
    }

    int max = c->r > c->g ? (c->r > c->b ? c->r : c->b) : (c->g > c->b ? c->g : c->b);
    int min = c->r < c->g ? (c->r < c->b ? c->r : c->b) : (c->g < c->b ? c->g : c->b);
    int d = max - min, hue = 0;
    if (d > 0) {
        if (max == c->r) hue = (c->g - c->b) * 256 / d;
        else if (max == c->g) hue = 512 + (c->b - c->r) * 256 / d;
        else hue = 1024 + (c->r - c->g) * 256 / d;
        if (hue < 0) hue += 1536;
    }
    int sat = max ? d * 255 / max : 0;
    int mx = PAL_X + clampi(hue * PAL_W / 1536, 0, PAL_W - 1);
    int my = PAL_Y + (255 - sat) * (PAL_H - 1) / 255;
    SDL_Color black = {0, 0, 0, 255};
    frame_rect(ren, mx - 11, my - 11, 23, 23, 3, black);
    fill(ren, mx - 18, my - 1, 37, 3, black);
    fill(ren, mx - 1, my - 18, 3, 37, black);
    frame_rect(ren, PAL_X - 3, PAL_Y - 3, PAL_W + 6, PAL_H + 6, 3, CYAN);

    for (int i = 0; i < 6; i++) {
        int x = PAL_X + (i % 3) * 245, y = 635 + (i / 3) * 100;
        SDL_Color p = {PRESETS[i][0], PRESETS[i][1], PRESETS[i][2], 255};
        fill(ren, x, y, 230, 80, PANEL);
        fill(ren, x + 10, y + 10, 210, 36, p);
        frame_rect(ren, x, y, 230, 80, 2, PURPLE);
        text_center(ren, x + 115, y + 56, 2, WHITE, PRESET_NAMES[i]);
    }

    char buf[48];
    snprintf(buf, sizeof(buf), "R: %d . G: %d . B: %d", c->r, c->g, c->b);
    text(ren, PAL_X, 870, 4, WHITE, buf);

    const char *status = failed ? "SAVE FAILED!" :
        (saved ? "SAVED! READY FOR GAMES (CIRCLE TO EXIT)" : "PRESS SAVE + SYNC TO APPLY IN GAMES");
    text(ren, 100, 1005, 3, saved ? CYAN : WHITE, status);
    fill(ren, 1380, 965, 440, 90, PURPLE);
    frame_rect(ren, 1380, 965, 440, 90, 4, CYAN);
    text_center(ren, 1600, 996, 4, WHITE, "SAVE + SYNC (X)");
}
static void draw_cursor(SDL_Renderer *ren, int x, int y, int pressed) {
    int s = pressed ? 9 : 14;
    frame_rect(ren, x - s, y - s, 2 * s + 1, 2 * s + 1, 3, CYAN);
    fill(ren, x - 2, y - 2, 5, 5, WHITE);
}

static int is_rainbow_or_off(int m) {
    return m == MODE_OFF || m == MODE_RAINBOW || m == MODE_WAVE_RAINBOW || m == MODE_PRISM_SHIFT || m == MODE_POLICE;
}

static int click(Config *c, int x, int y) {
    for (int i = 0; i < 8; i++) {
        int bx = 100 + (i % 2) * 410;
        int by = 278 + (i / 2) * 84;
        if (inside(x, y, bx, by, 390, 68)) c->mode = MODE_VALUES[i];
    }
    for (int i = 0; i < 6; i++) {
        if (inside(x, y, PAL_X + (i % 3) * 245, 635 + (i / 3) * 100, 230, 80)) {
            c->r = PRESETS[i][0];
            c->g = PRESETS[i][1];
            c->b = PRESETS[i][2];
            if (is_rainbow_or_off(c->mode)) c->mode = MODE_SOLID;
        }
    }
    if (inside(x, y, 80, 660, 840, 56)) return 1;
    if (inside(x, y, 80, 780, 840, 56)) return 2;
    if (inside(x, y, PAL_X, PAL_Y, PAL_W, PAL_H)) {
        if (is_rainbow_or_off(c->mode)) c->mode = MODE_SOLID;
        return 3;
    }
    return 0;
}

static void apply_drag(Config *c, int drag, int x, int y) {
    int px = clampi(x - 100, 0, 800);
    if (drag == 1) c->speed = 1 + (px * 9 + 400) / 800;
    if (drag == 2) c->brightness = 5 + (px * 95 + 400) / 800;
    if (drag == 3) palette_color(clampi(x - PAL_X, 0, PAL_W - 1), clampi(y - PAL_Y, 0, PAL_H - 1), &c->r, &c->g, &c->b);
}

static float stick_axis(int raw) {
    int v = raw - 128;
    int a = abs(v);
    if (a <= 22) return 0.0f;
    float t = (float)(a - 22) / 105.0f;
    if (t > 1.0f) t = 1.0f;
    float speed = 3.0f + 22.0f * t * t;
    return v < 0 ? -speed : speed;
}

int main(void) {
    setvbuf(stdout, NULL, _IONBF, 0);
    mkdir("/data", 0777);
    mkdir(DATA_DIR, 0777);
    lock_write(0);
    config_load();

    int32_t user = -1;
    sceUserServiceInitialize(NULL);
    sceUserServiceGetInitialUser(&user);
    scePadInit();
    g_pad = scePadGetHandle(user, 0, 0);
    if (g_pad < 0) {
        g_pad = scePadOpen(user, 0, 0, NULL);
    }

    SDL_Window *win = NULL;
    SDL_Renderer *ren = NULL;
    if (SDL_Init(SDL_INIT_VIDEO) == 0) {
        win = SDL_CreateWindow("Lightbar Studio (shcrypta)", SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED,
                               SCREEN_W, SCREEN_H, SDL_WINDOW_FULLSCREEN);
        if (!win) win = SDL_CreateWindow("Lightbar Studio (shcrypta)", 0, 0, SCREEN_W, SCREEN_H, 0);
    }
    if (win) ren = SDL_CreateRenderer(win, -1, SDL_RENDERER_SOFTWARE);
    SDL_Texture *pal_tex = ren ? build_palette_texture(ren) : NULL;
    sceSystemServiceHideSplashScreen();

    scePthreadMutexInit(&g_mutex, NULL, "lb_cfg");
    OrbisPthread thread;
    int threaded = scePthreadCreate(&thread, NULL, led_thread, NULL, "lb_led") == 0;

    Config c = g_cfg;
    float cx = SCREEN_W / 2.0f, cy = SCREEN_H / 2.0f;
    uint32_t prev = 0xFFFFFFFFu;
    int drag = 0, saved = 0, failed = 0, hold = 0;
    unsigned long frames = 0;

    while (ren) {
        uint32_t start = SDL_GetTicks();
        SDL_Event ev;
        while (SDL_PollEvent(&ev)) {
        }

        OrbisPadData pad;
        memset(&pad, 0, sizeof(pad));
        if (scePadReadState(g_pad, &pad) == 0 && pad.connected) {
            uint32_t now = pad.buttons;
            uint32_t pressed = now & ~prev;
            prev = now;

            cx += stick_axis(pad.leftStick.x);
            cy += stick_axis(pad.leftStick.y);

            uint32_t dpad = now & (ORBIS_PAD_BUTTON_UP | ORBIS_PAD_BUTTON_DOWN |
                                   ORBIS_PAD_BUTTON_LEFT | ORBIS_PAD_BUTTON_RIGHT);
            hold = dpad ? hold + 1 : 0;
            uint32_t step = hold > 12 ? dpad : (pressed & dpad);
            float px = hold > 12 ? 5.0f : 2.0f;
            if (step & ORBIS_PAD_BUTTON_UP) cy -= px;
            if (step & ORBIS_PAD_BUTTON_DOWN) cy += px;
            if (step & ORBIS_PAD_BUTTON_LEFT) cx -= px;
            if (step & ORBIS_PAD_BUTTON_RIGHT) cx += px;
            if (cx < 0) cx = 0;
            if (cy < 0) cy = 0;
            if (cx > SCREEN_W - 1) cx = SCREEN_W - 1;
            if (cy > SCREEN_H - 1) cy = SCREEN_H - 1;

            Config before = c;
            if (pressed & ORBIS_PAD_BUTTON_CROSS) {
                drag = click(&c, (int)cx, (int)cy);
                if (inside((int)cx, (int)cy, 1380, 965, 440, 90)) {
                    saved = config_save(&c);
                    failed = !saved;
                }
            }
            if (!(now & ORBIS_PAD_BUTTON_CROSS)) drag = 0;
            if (drag) apply_drag(&c, drag, (int)cx, (int)cy);
            if (memcmp(&before, &c, sizeof(c)) != 0) saved = 0;

            if (pressed & ORBIS_PAD_BUTTON_CIRCLE) break;
        } else {
            drag = 0;
        }

        scePthreadMutexLock(&g_mutex);
        g_cfg = c;
        uint32_t color = g_color;
        scePthreadMutexUnlock(&g_mutex);

        draw_ui(ren, pal_tex, &c, color, saved, failed);
        draw_cursor(ren, (int)cx, (int)cy, (prev & ORBIS_PAD_BUTTON_CROSS) != 0);
        SDL_RenderPresent(ren);

        if (++frames % 30 == 0) lock_write(frames);
        uint32_t used = SDL_GetTicks() - start;
        if (used < 16) SDL_Delay(16 - used);
    }

    __atomic_store_n(&g_running, 0, __ATOMIC_RELEASE);
    if (threaded) scePthreadJoin(thread, NULL);
    config_save(&c);
    unlink(LOCK_PATH);
    if (pal_tex) SDL_DestroyTexture(pal_tex);
    if (ren) SDL_DestroyRenderer(ren);
    if (win) SDL_DestroyWindow(win);
    SDL_Quit();

    sceSystemServiceLoadExec("exit", NULL);
    for (;;) {
        sceKernelUsleep(100000);
    }
}
