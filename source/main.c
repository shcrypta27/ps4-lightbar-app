#include <stdio.h>
#include <stdint.h>
#include <stdbool.h>
#include <string.h>
#include <math.h>
#include <sys/stat.h>
#include <orbis/libkernel.h>
#include <orbis/Pad.h>
#include <orbis/UserService.h>
#include <SDL.h>

#define W 1920
#define H 1080
#define CFG "/data/GoldHEN/lightbar_config.ini"

enum { MODE_STATIC, MODE_RAINBOW, MODE_BREATHING, MODE_PULSE, MODE_OFF, MODE_COUNT };
static const char *modes[MODE_COUNT] = {
    "NEURAL SOLID", "CYBER RAINBOW", "AI BREATHING", "QUANTUM PULSE", "OFFLINE (DEFAULT)"
};

typedef struct { int mode, r, g, b, speed, brightness; } Config;
static Config cfg = { 0, 0, 240, 255, 5, 100 };

static const struct { const char *name; int r, g, b; } presets[] = {
    {"CYBER CYAN", 0, 240, 255}, {"NEON VIOLET", 165, 55, 255}, {"PLASMA PINK", 255, 30, 140},
    {"MATRIX GREEN", 0, 235, 125}, {"SOLAR AMBER", 255, 165, 0}, {"PURE CORE", 255, 255, 255}
};

static int selected = 0, preset = 0, palette_x = 190, palette_y = 40;
static bool saved_banner = false, running = true;
static SDL_Window *window;
static SDL_Renderer *renderer;

static const uint8_t FONT5X7[][5] = {
    {0x00,0x00,0x00,0x00,0x00}, {0x3E,0x51,0x49,0x45,0x3E}, {0x00,0x42,0x7F,0x40,0x00},
    {0x42,0x61,0x51,0x49,0x46}, {0x21,0x41,0x45,0x4B,0x31}, {0x18,0x14,0x12,0x7F,0x10},
    {0x27,0x45,0x45,0x45,0x39}, {0x3C,0x4A,0x49,0x49,0x30}, {0x01,0x71,0x09,0x05,0x03},
    {0x36,0x49,0x49,0x49,0x36}, {0x06,0x49,0x49,0x29,0x1E}, {0x7E,0x11,0x11,0x11,0x7E},
    {0x7F,0x49,0x49,0x49,0x36}, {0x3E,0x41,0x41,0x41,0x22}, {0x7F,0x41,0x41,0x22,0x1C},
    {0x7F,0x49,0x49,0x49,0x41}, {0x7F,0x09,0x09,0x09,0x01}, {0x3E,0x41,0x49,0x49,0x7A},
    {0x7F,0x08,0x08,0x08,0x7F}, {0x00,0x41,0x7F,0x41,0x00}, {0x20,0x40,0x41,0x3F,0x01},
    {0x7F,0x08,0x14,0x22,0x41}, {0x7F,0x40,0x40,0x40,0x40}, {0x7F,0x02,0x0C,0x02,0x7F},
    {0x7F,0x04,0x08,0x10,0x7F}, {0x3E,0x41,0x41,0x41,0x3E}, {0x7F,0x09,0x09,0x09,0x06},
    {0x3E,0x41,0x51,0x21,0x5E}, {0x7F,0x09,0x19,0x29,0x46}, {0x46,0x49,0x49,0x49,0x31},
    {0x01,0x01,0x7F,0x01,0x01}, {0x3F,0x40,0x40,0x40,0x3F}, {0x1F,0x20,0x40,0x20,0x1F},
    {0x3F,0x40,0x38,0x40,0x3F}, {0x63,0x14,0x08,0x14,0x63}, {0x07,0x08,0x70,0x08,0x07},
    {0x61,0x51,0x49,0x45,0x43}, {0x00,0x36,0x36,0x00,0x00}, {0x08,0x08,0x08,0x08,0x08},
    {0x08,0x08,0x3E,0x08,0x08}, {0x20,0x10,0x08,0x04,0x02}, {0x00,0x1C,0x22,0x41,0x00},
    {0x00,0x41,0x22,0x1C,0x00}, {0x00,0x00,0x5F,0x00,0x00}, {0x08,0x14,0x22,0x41,0x00},
    {0x00,0x41,0x22,0x14,0x08}, {0x23,0x13,0x08,0x64,0x62}
};

static int glyph_idx(char c) {
    if (c >= 'a' && c <= 'z') c -= 32;
    if (c >= '0' && c <= '9') return 1 + (c - '0');
    if (c >= 'A' && c <= 'Z') return 11 + (c - 'A');
    switch (c) {
        case ':': return 37; case '-': return 38; case '+': return 39;
        case '/': return 40; case '(': return 41; case ')': return 42;
        case '!': return 43; case '<': return 44; case '>': return 45;
        case '%': return 46; default: return 0;
    }
}

static int clampi(int v, int a, int b) { return v < a ? a : v > b ? b : v; }

static void load_config(void) {
    FILE *f = fopen(CFG, "r");
    if (!f) return;
    fscanf(f, "mode=%d\nr=%d\ng=%d\nb=%d\nspeed=%d\nbrightness=%d\n",
           &cfg.mode, &cfg.r, &cfg.g, &cfg.b, &cfg.speed, &cfg.brightness);
    fclose(f);
}

static void save_config(void) {
    mkdir("/data/GoldHEN", 0777);
    FILE *f = fopen(CFG, "w");
    if (!f) return;
    fprintf(f, "mode=%d\nr=%d\ng=%d\nb=%d\nspeed=%d\nbrightness=%d\n",
            cfg.mode, cfg.r, cfg.g, cfg.b, cfg.speed, cfg.brightness);
    fclose(f);
    saved_banner = true;
}

static void hsv(float h, float s, float v, int *r, int *g, int *b) {
    float c = v * s, x = c * (1.0f - fabsf(fmodf(h / 60.0f, 2.0f) - 1.0f)), m = v - c, rr = 0, gg = 0, bb = 0;
    if (h < 60) { rr = c; gg = x; } else if (h < 120) { rr = x; gg = c; }
    else if (h < 180) { gg = c; bb = x; } else if (h < 240) { gg = x; bb = c; }
    else if (h < 300) { rr = x; bb = c; } else { rr = c; bb = x; }
    *r = (int)((rr + m) * 255); *g = (int)((gg + m) * 255); *b = (int)((bb + m) * 255);
}

static void apply_palette(void) {
    hsv((float)palette_x, 1.0f, (float)(200 - palette_y) / 200.0f, &cfg.r, &cfg.g, &cfg.b);
    cfg.mode = MODE_STATIC;
    saved_banner = false;
}

static void draw_rect(int x, int y, int w, int h, int r, int g, int b) {
    SDL_SetRenderDrawColor(renderer, r, g, b, 255);
    SDL_Rect q = { x, y, w, h };
    SDL_RenderFillRect(renderer, &q);
}

static void draw_text(const char *s, int x, int y, int scale, int r, int g, int b) {
    SDL_SetRenderDrawColor(renderer, r, g, b, 255);
    for (; *s; s++, x += 6 * scale) {
        int idx = glyph_idx(*s);
        if (idx == 0) continue;
        for (int col = 0; col < 5; col++) {
            uint8_t line = FONT5X7[idx][col];
            for (int row = 0; row < 7; row++) {
                if (line & (1 << row)) {
                    SDL_Rect p = { x + col * scale, y + row * scale, scale, scale };
                    SDL_RenderFillRect(renderer, &p);
                }
            }
        }
    }
}
static void draw_ui(uint32_t tick) {
    // Diep donker AI-canvas + subtiel tech-grid
    draw_rect(0, 0, W, H, 10, 12, 20);
    for (int gx = 0; gx < W; gx += 80) draw_rect(gx, 0, 1, H, 18, 22, 36);
    for (int gy = 0; gy < H; gy += 80) draw_rect(0, gy, W, 1, 18, 22, 36);

    // Neon AI top- en bottom-accentlijn
    draw_rect(0, 0, W, 5, 0, 240, 255);
    draw_rect(0, H - 5, W, 5, 138, 43, 226);

    // Header
    draw_text("LIGHTBAR AI STUDIO", 110, 55, 6, 240, 248, 255);
    draw_text("NEURAL DUALSHOCK 4 ENGINE  //  L3 STICK CONTROL", 112, 114, 3, 0, 220, 255);

    // Linker Kaart: AI Core Preview + Besturing met L3
    draw_rect(110, 180, 810, 760, 16, 20, 32);
    draw_rect(110, 180, 810, 3, 0, 240, 255);

    // AI Lightbar Core met pulserende gloed
    int pr = cfg.r * cfg.brightness / 100;
    int pg = cfg.g * cfg.brightness / 100;
    int pb = cfg.b * cfg.brightness / 100;
    int pulse = (int)(sinf((float)tick * 0.1f) * 8.0f);
    draw_rect(160, 225, 710, 155, 10, 12, 20);
    draw_rect(210 - pulse, 275 - pulse / 2, 610 + pulse * 2, 48 + pulse, pr / 3, pg / 3, pb / 3);
    draw_rect(225, 285, 580, 28, pr, pg, pb);
    draw_text("ACTIVE NEURAL LIGHTBAR", 335, 345, 2, 140, 180, 210);

    // 5 Overzichtelijke Rijen (bestuurbaar met L3 omhoog/omlaag & links/rechts!)
    char buf[64];
    const char *labels[5] = { "AI MODE", "PRESET", "SPEED", "BRIGHTNESS", "PALETTE PAD" };
    for (int i = 0; i < 5; i++) {
        int y = 415 + i * 102;
        bool sel = (selected == i);
        draw_rect(155, y - 14, 720, 74, sel ? 28 : 20, sel ? 36 : 24, sel ? 56 : 38);
        if (sel) {
            draw_rect(155, y - 14, 8, 74, 0, 240, 255);
            draw_rect(867, y - 14, 8, 74, 138, 43, 226);
        }

        draw_text(labels[i], 188, y + 10, 3, sel ? 255 : 155, sel ? 255 : 170, sel ? 255 : 195);

        if (i == 0) {
            snprintf(buf, sizeof(buf), "< %s >", modes[cfg.mode]);
            draw_text(buf, 440, y + 10, 3, 0, 240, 255);
        } else if (i == 1) {
            snprintf(buf, sizeof(buf), "< %s >", presets[preset].name);
            draw_text(buf, 440, y + 10, 3, presets[preset].r, presets[preset].g, presets[preset].b);
        } else if (i == 2) {
            draw_rect(440, y + 12, 310, 18, 35, 42, 60);
            draw_rect(440, y + 12, 310 * cfg.speed / 10, 18, 0, 240, 255);
            snprintf(buf, sizeof(buf), "%d", cfg.speed);
            draw_text(buf, 775, y + 10, 3, 240, 248, 255);
        } else if (i == 3) {
            draw_rect(440, y + 12, 310, 18, 35, 42, 60);
            draw_rect(440, y + 12, 310 * cfg.brightness / 100, 18, 138, 43, 226);
            snprintf(buf, sizeof(buf), "%d%%", cfg.brightness);
            draw_text(buf, 775, y + 10, 3, 240, 248, 255);
        } else {
            draw_text(sel ? "L3 STICK: MOVE CURSOR ->" : "SELECT TO PICK COLOR", 440, y + 10, 3, sel ? 0 : 120, sel ? 240 : 135, sel ? 255 : 160);
        }
    }

    // Rechter Kaart: Kleurenpalet
    draw_rect(970, 180, 840, 760, 16, 20, 32);
    draw_rect(970, 180, 840, 3, 138, 43, 226);
    draw_text("SPECTRUM MATRIX", 1020, 225, 3, 235, 242, 255);
    draw_text(selected == 4 ? "L3 ACTIVE ON PALETTE!" : "SELECT PALETTE PAD TO USE L3", 1020, 265, 2, selected == 4 ? 0 : 130, selected == 4 ? 240 : 145, selected == 4 ? 255 : 170);

    for (int y = 0; y < 200; y += 4) {
        for (int x = 0; x < 360; x += 4) {
            int r, g, b;
            hsv((float)x, 1.0f, (float)(200 - y) / 200.0f, &r, &g, &b);
            draw_rect(1030 + x * 2, 320 + y * 2, 8, 8, r, g, b);
        }
    }
    draw_rect(1030 + palette_x * 2 - 12, 320 + palette_y * 2 - 12, 28, 28, 255, 255, 255);
    draw_rect(1030 + palette_x * 2 - 6, 320 + palette_y * 2 - 6, 16, 16, cfg.r, cfg.g, cfg.b);

    snprintf(buf, sizeof(buf), "HEX/RGB: %d . %d . %d", cfg.r, cfg.g, cfg.b);
    draw_text(buf, 1030, 765, 3, 0, 240, 255);

    // Onderste balk
    draw_text("L3 STICK / DPAD: NAVIGATE & ADJUST", 110, 980, 3, 150, 165, 190);
    if (saved_banner) {
        draw_text("SYNCED WITH GOLDHEN! (CIRCLE TO EXIT)", 110, 1020, 3, 0, 245, 150);
    } else {
        draw_text("X: SAVE & SYNC    CIRCLE: EXIT", 110, 1020, 3, 240, 200, 80);
    }

    SDL_RenderPresent(renderer);
}

static void adjust(int dir) {
    saved_banner = false;
    if (selected == 0) cfg.mode = (cfg.mode + dir + MODE_COUNT) % MODE_COUNT;
    else if (selected == 1) {
        preset = (preset + dir + 6) % 6;
        cfg.r = presets[preset].r; cfg.g = presets[preset].g; cfg.b = presets[preset].b;
        cfg.mode = MODE_STATIC;
    } else if (selected == 2) cfg.speed = clampi(cfg.speed + dir, 1, 10);
    else if (selected == 3) cfg.brightness = clampi(cfg.brightness + dir * 5, 5, 100);
}

static OrbisPadColor effect_color(uint32_t tick) {
    OrbisPadColor c = { cfg.r, cfg.g, cfg.b, 0 };
    float t = (float)tick / 20.0f;
    if (cfg.mode == MODE_OFF) {
        c.r = c.g = c.b = 0;
    } else if (cfg.mode == MODE_RAINBOW) {
        float h = fmodf(t * 25.0f * cfg.speed, 360.0f);
        int rr = 0, gg = 0, bb = 0;
        hsv(h, 1.0f, 1.0f, &rr, &gg, &bb);
        c.r = (uint8_t)rr; c.g = (uint8_t)gg; c.b = (uint8_t)bb;
    } else if (cfg.mode == MODE_BREATHING) {
        float k = (sinf(t * cfg.speed * 0.7f) + 1.0f) * 0.5f;
        c.r = (uint8_t)(c.r * k); c.g = (uint8_t)(c.g * k); c.b = (uint8_t)(c.b * k);
    } else if (cfg.mode == MODE_PULSE) {
        float k = ((tick * cfg.speed / 15) % 2 == 0) ? 1.0f : 0.25f;
        c.r = (uint8_t)(c.r * k); c.g = (uint8_t)(c.g * k); c.b = (uint8_t)(c.b * k);
    }
    c.r = c.r * cfg.brightness / 100;
    c.g = c.g * cfg.brightness / 100;
    c.b = c.b * cfg.brightness / 100;
    return c;
}

int main(void) {
    load_config();
    sceUserServiceInitialize(NULL);
    scePadInit();

    int user = -1, handle = -1;
    if (sceUserServiceGetInitialUser(&user) == 0) handle = scePadGetHandle(user, 0, 0);

    if (SDL_Init(SDL_INIT_VIDEO) != 0) return 1;
    window = SDL_CreateWindow("Lightbar AI Studio", SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED, W, H, SDL_WINDOW_FULLSCREEN);
    if (!window) window = SDL_CreateWindow("Lightbar AI Studio", 0, 0, W, H, 0);
    renderer = SDL_CreateRenderer(window, -1, SDL_RENDERER_SOFTWARE);

    uint32_t tick = 0, prev = 0, stick_cooldown = 0;
    while (running) {
        SDL_Event ev;
        while (SDL_PollEvent(&ev)) { if (ev.type == SDL_QUIT) running = false; }

        if (handle < 0 && sceUserServiceGetInitialUser(&user) == 0) handle = scePadGetHandle(user, 0, 0);

        OrbisPadData d;
        memset(&d, 0, sizeof(d));
        if (handle >= 0 && scePadReadState(handle, &d) == 0) {
            uint32_t now = d.buttons;
            uint32_t pressed = now & ~prev;

            // D-Pad besturing
            if (pressed & ORBIS_PAD_BUTTON_UP)    selected = (selected + 4) % 5;
            if (pressed & ORBIS_PAD_BUTTON_DOWN)  selected = (selected + 1) % 5;
            if (pressed & ORBIS_PAD_BUTTON_LEFT)  adjust(-1);
            if (pressed & ORBIS_PAD_BUTTON_RIGHT) adjust(1);
            if (pressed & ORBIS_PAD_BUTTON_CROSS) save_config();
            if (pressed & ORBIS_PAD_BUTTON_CIRCLE) running = false;

            // Linker knuppel (L3) besturing voor ALLES!
            if (selected == 4) {
                // Op rij 5 (PALETTE PAD): L3 beweegt vrij over het hele kleurenpalet
                if (d.leftStick.x < 90)  { palette_x = clampi(palette_x - 5, 0, 359); apply_palette(); }
                if (d.leftStick.x > 165) { palette_x = clampi(palette_x + 5, 0, 359); apply_palette(); }
                if (d.leftStick.y < 90)  { palette_y = clampi(palette_y - 5, 0, 199); apply_palette(); }
                if (d.leftStick.y > 165) { palette_y = clampi(palette_y + 5, 0, 199); apply_palette(); }
            } else {
                // Op rijen 1-4: L3 bladert door het menu en past waardes aan
                if (stick_cooldown > 0) stick_cooldown--;
                else {
                    if (d.leftStick.y < 65)  { selected = (selected + 4) % 5; stick_cooldown = 7; }
                    if (d.leftStick.y > 190) { selected = (selected + 1) % 5; stick_cooldown = 7; }
                    if (d.leftStick.x < 65)  { adjust(-1); stick_cooldown = 5; }
                    if (d.leftStick.x > 190) { adjust(1);  stick_cooldown = 5; }
                }
            }

            prev = now;
            OrbisPadColor color = effect_color(++tick);
            scePadSetLightBar(handle, &color);
        }

        draw_ui(tick);
        SDL_Delay(33);
    }

    save_config();
    if (handle >= 0) scePadResetLightBar(handle);
    if (renderer) SDL_DestroyRenderer(renderer);
    if (window) SDL_DestroyWindow(window);
    SDL_Quit();
    return 0;
}
