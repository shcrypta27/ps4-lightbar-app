/* Lightbar Studio (shcrypta) - PS4 applicatie */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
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

enum { MODE_OFF = 0, MODE_SOLID, MODE_RAINBOW, MODE_BREATHING, MODE_PULSE };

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

static const char *MODE_NAMES[5] = {"NEURAL SOLID", "CYBER RAINBOW", "AI BREATHING", "QUANTUM PULSE", "OFFLINE"};
static const int MODE_VALUES[5] = {MODE_SOLID, MODE_RAINBOW, MODE_BREATHING, MODE_PULSE, MODE_OFF};
static const char *PRESET_NAMES[6] = {"CYBER CYAN", "NEON VIOLET", "PLASMA PINK", "MATRIX GREEN", "SOLAR AMBER", "PURE CORE"};
static const uint8_t PRESETS[6][3] = {{0, 240, 255}, {138, 43, 226}, {255, 20, 147}, {0, 255, 65}, {255, 160, 0}, {255, 255, 255}};

/* Gedeeld met de LED-thread, altijd onder g_mutex. */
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
    if (!f) {
        return;
    }
    char line[64];
    while (fgets(line, sizeof(line), f)) {
        int v;
        if (sscanf(line, "mode=%d", &v) == 1) g_cfg.mode = clampi(v, MODE_OFF, MODE_PULSE);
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
    if (!f) {
        return 0;
    }
    int ok = fprintf(f, "mode=%d\nr=%d\ng=%d\nb=%d\nspeed=%d\nbrightness=%d\n",
                     c->mode, c->r, c->g, c->b, c->speed, c->brightness) > 0;
    if (fclose(f) != 0) ok = 0;
    if (ok && rename(CONFIG_TMP, CONFIG_PATH) != 0) ok = 0;
    return ok;
}

/* De teller is een hartslag: stopt die, dan negeert de plugin het lockbestand. */
static void lock_write(unsigned long beat) {
    FILE *f = fopen(LOCK_PATH, "w");
    if (f) {
        fprintf(f, "%lu\n", beat);
        fclose(f);
    }
}

static void hue_to_rgb(int hue, int *r, int *g, int *b) {
    int region = (hue / 256) % 6;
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

static int smooth_wave(uint64_t t, uint64_t period) {
    int x = (int)((t % period) * 2000 / period);
    if (x > 1000) x = 2000 - x;
    return (int)((int64_t)x * x * (3000 - 2 * x) / 1000000);
}

/* Identiek aan de plugin, zodat app en games hetzelfde tonen. */
static uint32_t effect_color(const Config *c, uint64_t us) {
    int r = c->r, g = c->g, b = c->b;
    int level = 1000;
    uint64_t t = us / 1000 * (uint64_t)c->speed;

    if (c->mode == MODE_RAINBOW) {
        hue_to_rgb((int)((t / 12) % 1536), &r, &g, &b);
    } else if (c->mode == MODE_BREATHING) {
        level = 80 + smooth_wave(t, 16000) * 920 / 1000;
    } else if (c->mode == MODE_PULSE) {
        int p = (int)(t % 6000);
        level = 100;
        if (p < 900) level += smooth_wave((uint64_t)p, 900) * 900 / 1000;
        else if (p >= 1200 && p < 2100) level += smooth_wave((uint64_t)(p - 1200), 900) * 900 / 1000;
    }

    int scale = c->brightness * level / 100;
    r = r * scale / 1000;
    g = g * scale / 1000;
    b = b * scale / 1000;

    int peak = r > g ? (r > b ? r : b) : (g > b ? g : b);
    if (peak < 13) {
        if (peak == 0) {
            b = 13;
        } else {
            r = r * 13 / peak;
            g = g * 13 / peak;
            b = b * 13 / peak;
        }
    }
    return (uint32_t)r | ((uint32_t)g << 8) | ((uint32_t)b << 16);
}

static void *led_thread(void *arg) {
    (void)arg;
    while (__atomic_load_n(&g_running, __ATOMIC_ACQUIRE)) {
        scePthreadMutexLock(&g_mutex);
        Config c = g_cfg;
        scePthreadMutexUnlock(&g_mutex);

        uint32_t v = effect_color(&c, sceKernelGetProcessTime());

        scePthreadMutexLock(&g_mutex);
        g_color = v;
        scePthreadMutexUnlock(&g_mutex);

        if (c.mode != MODE_OFF && g_pad >= 0) {
            OrbisPadColor color = { (uint8_t)v, (uint8_t)(v >> 8), (uint8_t)(v >> 16), 255 };
            scePadSetLightBar(g_pad, &color);
        }
        sceKernelUsleep(2000);
    }
    return NULL;
}

static void fill(SDL_Renderer *ren, int x, int y, int w, int h, SDL_Color c) {
    SDL_Rect rc = {x, y, w, h};
    SDL_SetRenderDrawColor(ren, c.r, c.g, c.b, c.a);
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

/* Kleur op positie (x, y) van de spectrummatrix: x = tint, y = verzadiging. */
static void palette_color(int x, int y, int *r, int *g, int *b) {
    hue_to_rgb(x * 1536 / PAL_W, r, g, b);
    int sat = 255 - y * 255 / (PAL_H - 1);
    *r = 255 - (255 - *r) * sat / 255;
    *g = 255 - (255 - *g) * sat / 255;
    *b = 255 - (255 - *b) * sat / 255;
}

static void draw_static(SDL_Renderer *ren, SDL_Surface *s) {
    SDL_Color bg = {10, 12, 20, 255}, grid = {20, 25, 42, 255};
    fill(ren, 0, 0, SCREEN_W, SCREEN_H, bg);
    for (int x = 0; x < SCREEN_W; x += 60) fill(ren, x, 0, 1, SCREEN_H, grid);
    for (int y = 0; y < SCREEN_H; y += 60) fill(ren, 0, y, SCREEN_W, 1, grid);
    fill(ren, 0, 100, SCREEN_W, 3, CYAN);
    fill(ren, 0, 106, SCREEN_W, 2, PURPLE);
    fill(ren, 0, 940, SCREEN_W, 2, PURPLE);
    text_center(ren, SCREEN_W / 2, 32, 7, CYAN, "LIGHTBAR STUDIO (SHCRYPTA)");
    text(ren, 100, 140, 3, GREY, "LIVE LIGHTBAR PREVIEW");
    text(ren, PAL_X, 140, 3, GREY, "SPECTRUM MATRIX");
    text(ren, PAL_X, 590, 3, GREY, "QUICK COLOR PRESETS");
    text(ren, 100, 960, 2, GREY, "L3 / D-PAD: MOVE   X: CLICK   O: SAVE + EXIT");
    SDL_RenderPresent(ren);
    for (int y = 0; y < PAL_H; y++) {
        uint32_t *line = (uint32_t *)((uint8_t *)s->pixels + (PAL_Y + y) * s->pitch) + PAL_X;
        for (int x = 0; x < PAL_W; x++) {
            int r, g, b;
            palette_color(x, y, &r, &g, &b);
            line[x] = SDL_MapRGB(s->format, (uint8_t)r, (uint8_t)g, (uint8_t)b);
        }
    }
}

static void draw_slider(SDL_Renderer *ren, int y, const char *name, int value, int lo, int hi, const char *unit) {
    char buf[48];
    snprintf(buf, sizeof(buf), "%s: %d%s", name, value, unit);
    text(ren, 100, y - 40, 3, WHITE, buf);
    fill(ren, 100, y, 800, 26, PANEL);
    int w = (value - lo) * 800 / (hi - lo);
    fill(ren, 100, y, w, 26, PURPLE);
    fill(ren, 100 + w - 8, y - 8, 16, 42, CYAN);
}

static void draw_dynamic(SDL_Renderer *ren, const Config *c, uint32_t color, int saved, int failed) {
    SDL_Color led = {(uint8_t)color, (uint8_t)(color >> 8), (uint8_t)(color >> 16), 255};
    if (c->mode == MODE_OFF) {
        led = PANEL;
    }
    for (int i = 8; i > 0; i--) {
        SDL_Color glow = led;
        glow.a = (uint8_t)(12 + (8 - i) * 4);
        fill(ren, 100 - i * 5, 185 - i * 4, 800 + i * 10, 90 + i * 8, glow);
    }
    fill(ren, 100, 185, 800, 90, led);

    for (int i = 0; i < 5; i++) {
        int x = 100 + (i % 2) * 410, y = 330 + (i / 2) * 100;
        int on = c->mode == MODE_VALUES[i];
        fill(ren, x, y, 390, 80, PANEL);
        frame_rect(ren, x, y, 390, 80, on ? 5 : 2, on ? CYAN : PURPLE);
        text_center(ren, x + 195, y + 29, 3, on ? CYAN : WHITE, MODE_NAMES[i]);
    }

    draw_slider(ren, 700, "SPEED", c->speed, 1, 10, "");
    draw_slider(ren, 820, "BRIGHTNESS", c->brightness, 5, 100, "%");

    /* Kruis op de dichtstbijzijnde plek van de huidige kleur. */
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
    SDL_Color glow = {0, 240, 255, 70};
    int s = pressed ? 9 : 14;
    fill(ren, x - s - 4, y - s - 4, 2 * s + 9, 2 * s + 9, glow);
    frame_rect(ren, x - s, y - s, 2 * s + 1, 2 * s + 1, 3, CYAN);
    fill(ren, x - 2, y - 2, 5, 5, WHITE);
}

/* drag: 0 = geen, 1 = snelheid, 2 = helderheid, 3 = palet. */
static int click(Config *c, int x, int y) {
    for (int i = 0; i < 5; i++) {
        if (inside(x, y, 100 + (i % 2) * 410, 330 + (i / 2) * 100, 390, 80)) c->mode = MODE_VALUES[i];
    }
    for (int i = 0; i < 6; i++) {
        if (inside(x, y, PAL_X + (i % 3) * 245, 635 + (i / 3) * 100, 230, 80)) {
            c->r = PRESETS[i][0];
            c->g = PRESETS[i][1];
            c->b = PRESETS[i][2];
            if (c->mode == MODE_OFF || c->mode == MODE_RAINBOW) c->mode = MODE_SOLID;
        }
    }
    if (inside(x, y, 80, 685, 840, 56)) return 1;
    if (inside(x, y, 80, 805, 840, 56)) return 2;
    if (inside(x, y, PAL_X, PAL_Y, PAL_W, PAL_H)) {
        if (c->mode == MODE_OFF || c->mode == MODE_RAINBOW) c->mode = MODE_SOLID;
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
    float speed = 2.0f + 18.0f * t * t;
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
    SDL_Surface *screen = NULL, *bg = NULL;
    SDL_Renderer *ren = NULL;
    if (SDL_Init(SDL_INIT_VIDEO) == 0) {
        win = SDL_CreateWindow("Lightbar Studio (shcrypta)", SDL_WINDOWPOS_UNDEFINED, SDL_WINDOWPOS_UNDEFINED,
                               SCREEN_W, SCREEN_H, SDL_WINDOW_FULLSCREEN);
    }
    if (win) screen = SDL_GetWindowSurface(win);
    if (screen) ren = SDL_CreateSoftwareRenderer(screen);
    if (ren) {
        SDL_SetRenderDrawBlendMode(ren, SDL_BLENDMODE_BLEND);
        draw_static(ren, screen);
        bg = SDL_ConvertSurface(screen, screen->format, 0);
    }
    sceSystemServiceHideSplashScreen();

    scePthreadMutexInit(&g_mutex, NULL, "lb_cfg");
    OrbisPthread thread;
    int threaded = scePthreadCreate(&thread, NULL, led_thread, NULL, "lb_led") == 0;

    Config c = g_cfg;
    float cx = SCREEN_W / 2.0f, cy = SCREEN_H / 2.0f;
    uint32_t prev = 0xFFFFFFFFu; /* voorkomt een klik door een al ingedrukte knop */
    int drag = 0, saved = 0, failed = 0, hold = 0;
    unsigned long frames = 0;

    while (bg) {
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
            uint32_t step = hold > 18 ? dpad : (pressed & dpad);
            float px = hold > 18 ? 3.0f : 1.0f;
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

        SDL_BlitSurface(bg, NULL, screen, NULL);
        draw_dynamic(ren, &c, color, saved, failed);
        draw_cursor(ren, (int)cx, (int)cy, (prev & ORBIS_PAD_BUTTON_CROSS) != 0);
        SDL_RenderPresent(ren);
        SDL_UpdateWindowSurface(win);

        if (++frames % 30 == 0) lock_write(frames);
        uint32_t used = SDL_GetTicks() - start;
        if (used < 16) SDL_Delay(16 - used);
    }

    __atomic_store_n(&g_running, 0, __ATOMIC_RELEASE);
    if (threaded) scePthreadJoin(thread, NULL);
    config_save(&c);
    unlink(LOCK_PATH);
    if (bg) SDL_FreeSurface(bg);
    if (ren) SDL_DestroyRenderer(ren);
    if (win) SDL_DestroyWindow(win);
    SDL_Quit();

    sceSystemServiceLoadExec("exit", NULL);
    for (;;) {
        sceKernelUsleep(100000);
    }
}
