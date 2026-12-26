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

#define PAL_X 100
#define PAL_Y 215
#define PAL_W 960
#define PAL_H 490

#include "lb_effects.h"

enum {
    TAB_PALETTE = 0,
    TAB_EFFECTS,
    TAB_PRESETS,
    TAB_COUNT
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
    {'#', {0x0A, 0x0A, 0x1F, 0x0A, 0x1F, 0x0A, 0x0A}},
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
    {'.', {0x00, 0x00, 0x00, 0x00, 0x00, 0x0C, 0x0C}},
    {'_', {0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x1F}}
};

static const SDL_Color BG_DARK    = {10, 13, 18, 255};
static const SDL_Color CARD_BG    = {18, 23, 33, 255};
static const SDL_Color CARD_ALT   = {25, 32, 46, 255};
static const SDL_Color BORDER_DIM = {42, 52, 74, 255};
static const SDL_Color EMERALD    = {0, 230, 118, 255};
static const SDL_Color EMERALD_DK = {0, 120, 62, 255};
static const SDL_Color CYAN       = {0, 229, 255, 255};
static const SDL_Color WHITE      = {240, 244, 252, 255};
static const SDL_Color GREY       = {140, 152, 178, 255};
static const SDL_Color SHADOW     = {4, 6, 9, 255};

static const char *TAB_NAMES[TAB_COUNT] = {
    "1. PALETTE + HEX",
    "2. EFFECTS STUDIO",
    "3. COLOR PRESETS"
};

static const char *MODE_NAMES[MODE_MAX] = {
    "STATIC COLOR", "CYBER RAINBOW", "SMOOTH CYCLE", "WAVE RAINBOW", "PRISM SHIFT", "FAST STROBE",
    "BREATHING", "HEARTBEAT", "POLICE FLASH", "CYBERPUNK", "MATRIX RAIN", "FIRE EMBER",
    "OCEAN BREEZE", "AURORA", "PLASMA GLOW", "TOXIC LIME", "PRESET FADE", "SYSTEM OFF"
};

#define PRESET_TOTAL 18
static const char *PRESET_NAMES[PRESET_TOTAL] = {
    "LBS EMERALD", "CYBER CYAN", "ELECTRIC BLUE", "NEON VIOLET", "PLASMA PINK", "CRIMSON RED",
    "SOLAR ORANGE", "CYBER GOLD", "TOXIC LIME", "MINT WAVE", "DEEP INDIGO", "HOT MAGENTA",
    "CORAL GLOW", "ARCTIC ICE", "ROYAL PURPLE", "AMBER FLAME", "TURQUOISE", "PURE WHITE"
};

static const uint8_t PRESETS[PRESET_TOTAL][3] = {
    {0, 230, 118},   {0, 229, 255},   {31, 81, 255},   {138, 43, 226},  {255, 20, 147},  {220, 20, 60},
    {255, 94, 19},   {255, 190, 0},   {118, 255, 3},   {0, 255, 170},   {63, 81, 181},   {255, 0, 170},
    {255, 110, 90},  {160, 240, 255}, {157, 0, 255},   {255, 140, 0},   {0, 188, 212},   {255, 255, 255}
};

static Config g_cfg = { MODE_STATIC, 0, 230, 118, 5, 100 };
static uint32_t g_color;
static OrbisPthreadMutex g_mutex;
static int g_running = 1;
static int32_t g_pad = -1;

static int g_hexModal = 0;
static char g_hexBuf[16] = "00E676";
static int g_hexLen = 6;
static int clampi(int v, int lo, int hi) {
    return v < lo ? lo : (v > hi ? hi : v);
}

static void config_load(void) {
    FILE *f = fopen(CONFIG_PATH, "r");
    if (!f) return;
    char line[64];
    while (fgets(line, sizeof(line), f)) {
        int v;
        if (sscanf(line, "mode=%d", &v) == 1) g_cfg.mode = clampi(v, 0, MODE_MAX - 1);
        else if (sscanf(line, "r=%d", &v) == 1 || sscanf(line, "red=%d", &v) == 1) g_cfg.r = clampi(v, 0, 255);
        else if (sscanf(line, "g=%d", &v) == 1 || sscanf(line, "green=%d", &v) == 1) g_cfg.g = clampi(v, 0, 255);
        else if (sscanf(line, "b=%d", &v) == 1 || sscanf(line, "blue=%d", &v) == 1) g_cfg.b = clampi(v, 0, 255);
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
    int m = clampi(c->mode, 0, MODE_MAX - 1);
    uint32_t v = lb_color(m, c->r, c->g, c->b, c->speed, c->brightness, us / 1000u);
    return (v >> 16) | (v & 0x00FF00u) | ((v & 0xFFu) << 16);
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
        sceKernelUsleep(16000);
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

static void draw_card(SDL_Renderer *ren, int x, int y, int w, int h, int active) {
    fill(ren, x + 4, y + 4, w, h, SHADOW);
    fill(ren, x, y, w, h, active ? CARD_ALT : CARD_BG);
    frame_rect(ren, x, y, w, h, active ? 3 : 2, active ? EMERALD : BORDER_DIM);
}

static void text_raw(SDL_Renderer *ren, int x, int y, int s, SDL_Color c, const char *str) {
    if (!str) return;
    for (; *str; str++, x += 6 * s) {
        char ch = *str;
        if (ch >= 'a' && ch <= 'z') ch = (char)(ch - 'a' + 'A');
        for (size_t i = 0; i < sizeof(FONT) / sizeof(FONT[0]); i++) {
            if (FONT[i].ch != ch) continue;
            for (int row = 0; row < 7; row++) {
                for (int col = 0; col < 5; col++) {
                    if (FONT[i].row[row] & (0x10 >> col)) {
                        fill(ren, x + col * s, y + row * s, s, s, c);
                    }
                }
            }
            break;
        }
    }
}

static void text(SDL_Renderer *ren, int x, int y, int s, SDL_Color c, const char *str) {
    int off = s >= 4 ? 3 : 2;
    text_raw(ren, x + off, y + off, s, SHADOW, str);
    text_raw(ren, x, y, s, c, str);
}

static void text_center(SDL_Renderer *ren, int cx, int y, int s, SDL_Color c, const char *str) {
    if (!str) return;
    int x = cx - ((int)strlen(str) * 6 - 1) * s / 2;
    text(ren, x, y, s, c, str);
}

static int inside(int px, int py, int x, int y, int w, int h) {
    return px >= x && px < x + w && py >= y && py < y + h;
}

static void palette_color(int x, int y, int *r, int *g, int *b) {
    hue_to_rgb(x * 1536 / PAL_W, r, g, b);
    int mid = PAL_H / 2;
    if (y < mid) {
        int sat = y * 255 / mid;
        *r = 255 - (255 - *r) * sat / 255;
        *g = 255 - (255 - *g) * sat / 255;
        *b = 255 - (255 - *b) * sat / 255;
    } else {
        int val = 255 - (y - mid) * 215 / (PAL_H - mid);
        *r = *r * val / 255;
        *g = *g * val / 255;
        *b = *b * val / 255;
    }
}

/* Direct ARGB8888 texture upload (avoids SDL_Surface crash on PS4) */
static SDL_Texture *build_palette_texture(SDL_Renderer *ren) {
    SDL_Texture *tex = SDL_CreateTexture(ren, SDL_PIXELFORMAT_ARGB8888,
                                         SDL_TEXTUREACCESS_STATIC, PAL_W, PAL_H);
    if (!tex) return NULL;
    uint32_t *pixels = (uint32_t *)malloc((size_t)PAL_W * (size_t)PAL_H * sizeof(uint32_t));
    if (!pixels) {
        SDL_DestroyTexture(tex);
        return NULL;
    }
    for (int y = 0; y < PAL_H; y++) {
        uint32_t *row = pixels + (size_t)y * (size_t)PAL_W;
        for (int x = 0; x < PAL_W; x++) {
            int r, g, b;
            palette_color(x, y, &r, &g, &b);
            row[x] = 0xFF000000u | ((uint32_t)r << 16) | ((uint32_t)g << 8) | (uint32_t)b;
        }
    }
    SDL_UpdateTexture(tex, NULL, pixels, PAL_W * (int)sizeof(uint32_t));
    free(pixels);
    return tex;
}
static void draw_bar(SDL_Renderer *ren, int x, int y, int w, const char *label, int val, int lo, int hi, SDL_Color fillCol) {
    char buf[64];
    snprintf(buf, sizeof(buf), "%s: %d", label, val);
    text(ren, x, y - 34, 3, WHITE, buf);
    fill(ren, x, y, w, 26, CARD_ALT);
    frame_rect(ren, x, y, w, 26, 2, BORDER_DIM);
    int fw = (val - lo) * w / (hi - lo);
    if (fw > 0) fill(ren, x, y, fw, 26, fillCol);
    fill(ren, x + fw - 7, y - 6, 14, 38, WHITE);
}

static int is_color_ignored_mode(int m) {
    return m != MODE_STATIC && m != MODE_BREATHING && m != MODE_HEARTBEAT;
}

static void sync_hex_from_cfg(const Config *c) {
    snprintf(g_hexBuf, sizeof(g_hexBuf), "%02X%02X%02X", c->r, c->g, c->b);
    g_hexLen = 6;
}

static void apply_hex_to_cfg(Config *c) {
    char padded[8];
    memset(padded, '0', 6);
    padded[6] = '\0';
    for (int i = 0; i < g_hexLen && i < 6; i++) {
        padded[i] = g_hexBuf[i];
    }
    unsigned int val = 0;
    if (sscanf(padded, "%6x", &val) == 1) {
        c->r = (int)((val >> 16) & 0xFFu);
        c->g = (int)((val >> 8) & 0xFFu);
        c->b = (int)(val & 0xFFu);
        if (is_color_ignored_mode(c->mode)) c->mode = MODE_STATIC;
    }
}

static void draw_header_and_preview(SDL_Renderer *ren, const Config *c, uint32_t color, int tab, int saved, int failed) {
    fill(ren, 0, 0, SCREEN_W, SCREEN_H, BG_DARK);

    fill(ren, 0, 0, SCREEN_W, 96, CARD_BG);
    fill(ren, 0, 96, SCREEN_W, 3, EMERALD);
    text(ren, 60, 28, 5, EMERALD, "LBS");
    text(ren, 175, 32, 4, WHITE, "LIGHTBAR STUDIO");

    for (int i = 0; i < TAB_COUNT; i++) {
        int tx = 650 + i * 330;
        int on = (tab == i);
        fill(ren, tx, 18, 310, 62, on ? EMERALD_DK : CARD_ALT);
        frame_rect(ren, tx, 18, 310, 62, on ? 3 : 2, on ? EMERALD : BORDER_DIM);
        text_center(ren, tx + 155, 39, 3, on ? WHITE : GREY, TAB_NAMES[i]);
    }
    text(ren, 1665, 38, 3, EMERALD, "[R1 / R2]");

    draw_card(ren, 1120, 130, 720, 780, 0);
    text(ren, 1160, 160, 3, GREY, "LIVE DUALSHOCK 4 PREVIEW");

    SDL_Color led = {(uint8_t)color, (uint8_t)(color >> 8), (uint8_t)(color >> 16), 255};
    if (c->mode == MODE_OFF) led = CARD_ALT;
    SDL_Color glow1 = {(uint8_t)(led.r / 4), (uint8_t)(led.g / 4), (uint8_t)(led.b / 4), 255};
    SDL_Color glow2 = {(uint8_t)(led.r / 2), (uint8_t)(led.g / 2), (uint8_t)(led.b / 2), 255};

    fill(ren, 1165, 215, 630, 130, glow1);
    fill(ren, 1185, 230, 590, 100, glow2);
    fill(ren, 1210, 248, 540, 64, led);
    frame_rect(ren, 1210, 248, 540, 64, 3, WHITE);

    int safeMode = clampi(c->mode, 0, MODE_MAX - 1);
    char hexStr[32], rgbStr[64], modeStr[64];
    snprintf(hexStr, sizeof(hexStr), "HEX: #%02X%02X%02X", c->r, c->g, c->b);
    snprintf(rgbStr, sizeof(rgbStr), "RGB: %d, %d, %d", c->r, c->g, c->b);
    snprintf(modeStr, sizeof(modeStr), "ACTIVE: %s", MODE_NAMES[safeMode]);

    text(ren, 1160, 385, 4, EMERALD, hexStr);
    text(ren, 1160, 440, 3, WHITE, rgbStr);
    text(ren, 1160, 490, 3, CYAN, modeStr);

    draw_bar(ren, 1160, 595, 640, "EFFECT SPEED", c->speed, 1, 10, EMERALD);
    draw_bar(ren, 1160, 705, 640, "BRIGHTNESS (%)", c->brightness, 5, 100, CYAN);

    draw_card(ren, 1160, 780, 305, 95, 0);
    text_center(ren, 1312, 816, 3, EMERALD, "HEX CODE [SQUARE]");

    fill(ren, 1495, 780, 305, 95, EMERALD_DK);
    frame_rect(ren, 1495, 780, 305, 95, 3, EMERALD);
    text_center(ren, 1647, 816, 3, WHITE, "SAVE + SYNC [X]");

    fill(ren, 0, 945, SCREEN_W, 135, CARD_BG);
    fill(ren, 0, 945, SCREEN_W, 2, BORDER_DIM);
    const char *status = failed ? "ERROR: COULD NOT SAVE CONFIG!" :
        (saved ? "SAVED TO GOLDHEN! ZERO-FLICKER PLUGIN SYNCED" : "R1/R2: SWITCH TAB   SQUARE: HEX INPUT   X: SELECT   O: SAVE & EXIT");
    text(ren, 80, 995, 3, saved ? EMERALD : GREY, status);
}

static void draw_tab_palette(SDL_Renderer *ren, SDL_Texture *pal_tex, const Config *c) {
    draw_card(ren, 70, 130, 1020, 780, 0);
    text(ren, 100, 160, 3, GREY, "FULL SPECTRUM PALETTE (CLICK OR DRAG)");

    if (pal_tex) {
        SDL_Rect dst = {PAL_X, PAL_Y, PAL_W, PAL_H};
        SDL_RenderCopy(ren, pal_tex, NULL, &dst);
    }
    frame_rect(ren, PAL_X - 3, PAL_Y - 3, PAL_W + 6, PAL_H + 6, 3, EMERALD);

    SDL_Color rCol = {255, 65, 85, 255};
    SDL_Color gCol = {0, 230, 118, 255};
    SDL_Color bCol = {40, 140, 255, 255};
    draw_bar(ren, 100, 765, 300, "RED", c->r, 0, 255, rCol);
    draw_bar(ren, 430, 765, 300, "GREEN", c->g, 0, 255, gCol);
    draw_bar(ren, 760, 765, 300, "BLUE", c->b, 0, 255, bCol);

    text(ren, 100, 845, 3, EMERALD, "TIP: PRESS SQUARE ANYWHERE TO TYPE A #HEX COLOR CODE");
}

static void draw_tab_effects(SDL_Renderer *ren, const Config *c) {
    draw_card(ren, 70, 130, 1020, 780, 0);
    text(ren, 100, 160, 3, GREY, "SELECT LIGHTING EFFECT (18 MODES)");

    for (int i = 0; i < MODE_MAX; i++) {
        int col = i % 3;
        int row = i / 3;
        int x = 100 + col * 325;
        int y = 215 + row * 110;
        int on = (c->mode == i);
        draw_card(ren, x, y, 305, 92, on);
        if (on) fill(ren, x, y, 10, 92, EMERALD);
        text_center(ren, x + 155, y + 36, 3, on ? EMERALD : WHITE, MODE_NAMES[i]);
    }
}

static void draw_tab_presets(SDL_Renderer *ren, const Config *c) {
    draw_card(ren, 70, 130, 1020, 780, 0);
    text(ren, 100, 160, 3, GREY, "CURATED COLOR PRESETS (18 SWATCHES)");

    for (int i = 0; i < PRESET_TOTAL; i++) {
        int col = i % 3;
        int row = i / 3;
        int x = 100 + col * 325;
        int y = 215 + row * 110;
        int match = (c->r == PRESETS[i][0] && c->g == PRESETS[i][1] && c->b == PRESETS[i][2]);
        draw_card(ren, x, y, 305, 92, match);
        SDL_Color sw = {PRESETS[i][0], PRESETS[i][1], PRESETS[i][2], 255};
        fill(ren, x + 14, y + 16, 60, 60, sw);
        frame_rect(ren, x + 14, y + 16, 60, 60, 2, WHITE);
        text(ren, x + 88, y + 36, 2, match ? EMERALD : WHITE, PRESET_NAMES[i]);
    }
}

static void draw_hex_modal(SDL_Renderer *ren) {
    draw_card(ren, 520, 180, 880, 700, 1);
    text_center(ren, 960, 215, 4, EMERALD, "ENTER HEX COLOR CODE");

    char disp[32];
    disp[0] = '#';
    for (int i = 0; i < 6; i++) {
        disp[i + 1] = (i < g_hexLen) ? g_hexBuf[i] : '_';
    }
    disp[7] = '\0';

    char padded[8];
    memset(padded, '0', 6);
    padded[6] = '\0';
    for (int i = 0; i < g_hexLen && i < 6; i++) {
        padded[i] = g_hexBuf[i];
    }
    unsigned int val = 0;
    sscanf(padded, "%6x", &val);
    SDL_Color prevCol = {(uint8_t)((val >> 16) & 0xFFu), (uint8_t)((val >> 8) & 0xFFu), (uint8_t)(val & 0xFFu), 255};

    fill(ren, 580, 280, 460, 84, CARD_BG);
    frame_rect(ren, 580, 280, 460, 84, 3, CYAN);
    text_center(ren, 810, 305, 5, WHITE, disp);

    fill(ren, 1070, 280, 270, 84, prevCol);
    frame_rect(ren, 1070, 280, 270, 84, 3, WHITE);

    static const char *KEYS[16] = {
        "0", "1", "2", "3",
        "4", "5", "6", "7",
        "8", "9", "A", "B",
        "C", "D", "E", "F"
    };
    for (int i = 0; i < 16; i++) {
        int kx = 580 + (i % 4) * 195;
        int ky = 395 + (i / 4) * 90;
        draw_card(ren, kx, ky, 175, 74, 0);
        text_center(ren, kx + 87, ky + 24, 4, WHITE, KEYS[i]);
    }

    draw_card(ren, 580, 765, 240, 80, 0);
    text_center(ren, 700, 793, 3, CYAN, "BACKSPACE");

    fill(ren, 840, 765, 250, 80, EMERALD_DK);
    frame_rect(ren, 840, 765, 250, 80, 3, EMERALD);
    text_center(ren, 965, 793, 3, WHITE, "APPLY [X]");

    draw_card(ren, 1110, 765, 230, 80, 0);
    text_center(ren, 1225, 793, 3, GREY, "CANCEL [O]");
}
static void draw_cursor(SDL_Renderer *ren, int x, int y, int pressed) {
    int s = pressed ? 10 : 15;
    frame_rect(ren, x - s - 1, y - s - 1, 2 * s + 3, 2 * s + 3, 2, SHADOW);
    frame_rect(ren, x - s, y - s, 2 * s + 1, 2 * s + 1, 3, EMERALD);
    fill(ren, x - 2, y - 2, 5, 5, WHITE);
}

static void handle_hex_modal_click(Config *c, int x, int y, int *saved, int *failed) {
    static const char CHARS[16] = {
        '0','1','2','3','4','5','6','7','8','9','A','B','C','D','E','F'
    };
    for (int i = 0; i < 16; i++) {
        int kx = 580 + (i % 4) * 195;
        int ky = 395 + (i / 4) * 90;
        if (inside(x, y, kx, ky, 175, 74)) {
            if (g_hexLen >= 6) {
                g_hexLen = 0;
                memset(g_hexBuf, 0, sizeof(g_hexBuf));
            }
            g_hexBuf[g_hexLen++] = CHARS[i];
            g_hexBuf[g_hexLen] = '\0';
            return;
        }
    }
    if (inside(x, y, 580, 765, 240, 80)) {
        if (g_hexLen > 0) g_hexBuf[--g_hexLen] = '\0';
        return;
    }
    if (inside(x, y, 840, 765, 250, 80)) {
        apply_hex_to_cfg(c);
        *saved = config_save(c);
        *failed = !(*saved);
        g_hexModal = 0;
        return;
    }
    if (inside(x, y, 1110, 765, 230, 80)) {
        g_hexModal = 0;
    }
}

static int handle_click(Config *c, int *tab, int x, int y, int *saved, int *failed) {
    for (int i = 0; i < TAB_COUNT; i++) {
        if (inside(x, y, 650 + i * 330, 18, 310, 62)) {
            *tab = i;
            return 0;
        }
    }

    if (inside(x, y, 1150, 580, 660, 56)) return 1;
    if (inside(x, y, 1150, 690, 660, 56)) return 2;
    if (inside(x, y, 1160, 780, 305, 95)) {
        sync_hex_from_cfg(c);
        g_hexModal = 1;
        return 0;
    }
    if (inside(x, y, 1495, 780, 305, 95)) {
        *saved = config_save(c);
        *failed = !(*saved);
        return 0;
    }

    if (*tab == TAB_PALETTE) {
        if (inside(x, y, PAL_X, PAL_Y, PAL_W, PAL_H)) {
            if (is_color_ignored_mode(c->mode)) c->mode = MODE_STATIC;
            return 3;
        }
        if (inside(x, y, 95, 750, 310, 56)) {
            if (is_color_ignored_mode(c->mode)) c->mode = MODE_STATIC;
            return 4;
        }
        if (inside(x, y, 425, 750, 310, 56)) {
            if (is_color_ignored_mode(c->mode)) c->mode = MODE_STATIC;
            return 5;
        }
        if (inside(x, y, 755, 750, 310, 56)) {
            if (is_color_ignored_mode(c->mode)) c->mode = MODE_STATIC;
            return 6;
        }
    } else if (*tab == TAB_EFFECTS) {
        for (int i = 0; i < MODE_MAX; i++) {
            int cx = 100 + (i % 3) * 325;
            int cy = 215 + (i / 3) * 110;
            if (inside(x, y, cx, cy, 305, 92)) {
                c->mode = i;
                return 0;
            }
        }
    } else if (*tab == TAB_PRESETS) {
        for (int i = 0; i < PRESET_TOTAL; i++) {
            int cx = 100 + (i % 3) * 325;
            int cy = 215 + (i / 3) * 110;
            if (inside(x, y, cx, cy, 305, 92)) {
                c->r = PRESETS[i][0];
                c->g = PRESETS[i][1];
                c->b = PRESETS[i][2];
                if (is_color_ignored_mode(c->mode)) c->mode = MODE_STATIC;
                return 0;
            }
        }
    }
    return 0;
}

static void apply_drag(Config *c, int drag, int x, int y) {
    if (drag == 1) {
        int px = clampi(x - 1160, 0, 640);
        c->speed = 1 + (px * 9 + 320) / 640;
    } else if (drag == 2) {
        int px = clampi(x - 1160, 0, 640);
        c->brightness = 5 + (px * 95 + 320) / 640;
    } else if (drag == 3) {
        palette_color(clampi(x - PAL_X, 0, PAL_W - 1), clampi(y - PAL_Y, 0, PAL_H - 1), &c->r, &c->g, &c->b);
    } else if (drag == 4) {
        c->r = clampi((x - 100) * 255 / 300, 0, 255);
    } else if (drag == 5) {
        c->g = clampi((x - 430) * 255 / 300, 0, 255);
    } else if (drag == 6) {
        c->b = clampi((x - 760) * 255 / 300, 0, 255);
    }
}

static float stick_axis(int raw) {
    int v = raw - 128;
    int a = abs(v);
    if (a <= 22) return 0.0f;
    float t = (float)(a - 22) / 105.0f;
    if (t > 1.0f) t = 1.0f;
    float speed = 4.0f + 24.0f * t * t;
    return v < 0 ? -speed : speed;
}

int main(void) {
    setvbuf(stdout, NULL, _IONBF, 0);
    mkdir("/data", 0777);
    mkdir(DATA_DIR, 0777);
    lock_write(0);
    config_load();
    sync_hex_from_cfg(&g_cfg);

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
    int tab = TAB_PALETTE;
    float cx = 580.0f, cy = 460.0f;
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
            uint32_t step = hold > 10 ? dpad : (pressed & dpad);
            float px = hold > 10 ? 7.0f : 3.0f;
            if (step & ORBIS_PAD_BUTTON_UP) cy -= px;
            if (step & ORBIS_PAD_BUTTON_DOWN) cy += px;
            if (step & ORBIS_PAD_BUTTON_LEFT) cx -= px;
            if (step & ORBIS_PAD_BUTTON_RIGHT) cx += px;
            if (cx < 0) cx = 0;
            if (cy < 0) cy = 0;
            if (cx > SCREEN_W - 1) cx = SCREEN_W - 1;
            if (cy > SCREEN_H - 1) cy = SCREEN_H - 1;

            Config before = c;

            if (g_hexModal) {
                if (pressed & ORBIS_PAD_BUTTON_CROSS) {
                    handle_hex_modal_click(&c, (int)cx, (int)cy, &saved, &failed);
                }
                if (pressed & ORBIS_PAD_BUTTON_CIRCLE) {
                    g_hexModal = 0;
                }
            } else {
                if ((pressed & ORBIS_PAD_BUTTON_R1) || (pressed & ORBIS_PAD_BUTTON_R2)) {
                    tab = (tab + 1) % TAB_COUNT;
                    drag = 0;
                }
                if ((pressed & ORBIS_PAD_BUTTON_L1) || (pressed & ORBIS_PAD_BUTTON_L2)) {
                    tab = (tab + TAB_COUNT - 1) % TAB_COUNT;
                    drag = 0;
                }

                if (pressed & ORBIS_PAD_BUTTON_SQUARE) {
                    sync_hex_from_cfg(&c);
                    g_hexModal = 1;
                    drag = 0;
                }

                if (pressed & ORBIS_PAD_BUTTON_CROSS) {
                    drag = handle_click(&c, &tab, (int)cx, (int)cy, &saved, &failed);
                }
                if (!(now & ORBIS_PAD_BUTTON_CROSS)) drag = 0;
                if (drag) apply_drag(&c, drag, (int)cx, (int)cy);

                if (pressed & ORBIS_PAD_BUTTON_CIRCLE) break;
            }

            if (memcmp(&before, &c, sizeof(c)) != 0) saved = 0;
        } else {
            drag = 0;
        }

        scePthreadMutexLock(&g_mutex);
        g_cfg = c;
        uint32_t color = g_color;
        scePthreadMutexUnlock(&g_mutex);

        draw_header_and_preview(ren, &c, color, tab, saved, failed);
        if (tab == TAB_PALETTE) draw_tab_palette(ren, pal_tex, &c);
        else if (tab == TAB_EFFECTS) draw_tab_effects(ren, &c);
        else if (tab == TAB_PRESETS) draw_tab_presets(ren, &c);

        if (g_hexModal) draw_hex_modal(ren);
        draw_cursor(ren, (int)cx, (int)cy, (prev & ORBIS_PAD_BUTTON_CROSS) != 0);
        SDL_RenderPresent(ren);

        if (++frames % 25 == 0) lock_write(frames);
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
