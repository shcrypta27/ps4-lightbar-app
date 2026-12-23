#include <stdio.h>
#include <stdint.h>
#include <stdbool.h>
#include <string.h>
#include <math.h>
#include <sys/stat.h>
#include <unistd.h>
#include <orbis/libkernel.h>
#include <orbis/Pad.h>
#include <orbis/UserService.h>
#include <orbis/SystemService.h>
#include <SDL.h>

#define W 1920
#define H 1080
#define CFG "/data/GoldHEN/lightbar_config.ini"
#define LOCK_FILE "/data/GoldHEN/lightbar_app.lock"

enum { MODE_STATIC, MODE_RAINBOW, MODE_BREATHING, MODE_PULSE, MODE_OFF, MODE_COUNT };
static const char *modes[MODE_COUNT] = {
    "NEURAL SOLID", "CYBER RAINBOW", "AI BREATHING", "QUANTUM PULSE", "OFFLINE"
};

typedef struct { int mode, r, g, b, speed, brightness; } Config;
static Config cfg = { 0, 0, 240, 255, 5, 100 };

static const struct { const char *name; int r, g, b; } presets[] = {
    {"CYBER CYAN", 0, 240, 255}, {"NEON VIOLET", 165, 55, 255}, {"PLASMA PINK", 255, 30, 140},
    {"MATRIX GREEN", 0, 235, 125}, {"SOLAR AMBER", 255, 165, 0}, {"PURE CORE", 255, 255, 255}
};

static int cur_x = 960, cur_y = 540;
static int palette_x = 180, palette_y = 40;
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
static bool in_box(int x, int y, int bx, int by, int bw, int bh) {
    return x >= bx && x <= bx + bw && y >= by && y <= by + bh;
}

static void set_lock(bool active) {
    mkdir("/data/GoldHEN", 0777);
    if (active) {
        FILE *f = fopen(LOCK_FILE, "w");
        if (f) { fputs("1", f); fclose(f); }
    } else {
        unlink(LOCK_FILE);
    }
}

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
static void handle_click(int x, int y, bool just_pressed) {
    if (in_box(x, y, 1030, 270, 720, 360)) {
        palette_x = clampi((x - 1030) / 2, 0, 359);
        palette_y = clampi((y - 270) / 2, 0, 179);
        hsv((float)palette_x, 1.0f, (float)(180 - palette_y) / 180.0f, &cfg.r, &cfg.g, &cfg.b);
        cfg.mode = MODE_STATIC;
        saved_banner = false;
    }

    if (in_box(x, y, 160, 690, 700, 50)) {
        cfg.speed = clampi(1 + (x - 160) * 10 / 700, 1, 10);
        saved_banner = false;
    }

    if (in_box(x, y, 160, 790, 700, 50)) {
        cfg.brightness = clampi((x - 160) * 100 / 700, 5, 100);
        saved_banner = false;
    }

    if (!just_pressed) return;

    for (int i = 0; i < MODE_COUNT; i++) {
        int bx = 160 + (i % 3) * 240;
        int by = 435 + (i / 3) * 85;
        if (in_box(x, y, bx, by, 225, 68)) {
            cfg.mode = i;
            saved_banner = false;
        }
    }

    for (int i = 0; i < 6; i++) {
        int bx = 1030 + (i % 3) * 245;
        int by = 680 + (i / 3) * 85;
        if (in_box(x, y, bx, by, 230, 68)) {
            cfg.r = presets[i].r; cfg.g = presets[i].g; cfg.b = presets[i].b;
            cfg.mode = MODE_STATIC;
            saved_banner = false;
        }
    }

    if (in_box(x, y, 1380, 965, 430, 70)) {
        save_config();
    }
}

static void draw_ui(uint32_t tick) {
    draw_rect(0, 0, W, H, 10, 12, 20);
    for (int gx = 0; gx < W; gx += 80) draw_rect(gx, 0, 1, H, 18, 22, 36);
    for (int gy = 0; gy < H; gy += 80) draw_rect(0, gy, W, 1, 18, 22, 36);

    draw_rect(0, 0, W, 6, 0, 240, 255);
    draw_rect(0, H - 6, W, 6, 138, 43, 226);

    draw_text("LIGHTBAR STUDIO (SHCRYPTA)", 110, 48, 6, 240, 248, 255);
    draw_text("NEURAL DUALSHOCK 4 INTERFACE  //  MOVE L3 CURSOR & PRESS X", 112, 108, 3, 0, 220, 255);

    draw_rect(110, 165, 810, 770, 16, 20, 32);
    draw_rect(110, 165, 810, 3, 0, 240, 255);

    int pr = cfg.r * cfg.brightness / 100;
    int pg = cfg.g * cfg.brightness / 100;
    int pb = cfg.b * cfg.brightness / 100;
    int pulse = (int)(sinf((float)tick * 0.05f) * 6.0f);
    draw_rect(160, 200, 710, 145, 10, 12, 20);
    draw_rect(210 - pulse, 245 - pulse / 2, 610 + pulse * 2, 46 + pulse, pr / 3, pg / 3, pb / 3);
    draw_rect(225, 255, 580, 26, pr, pg, pb);
    draw_text("LIVE CONTROLLER LIGHTBAR", 345, 312, 2, 140, 180, 210);

    draw_text("SELECT AI MODE", 160, 385, 3, 220, 230, 245);
    for (int i = 0; i < MODE_COUNT; i++) {
        int bx = 160 + (i % 3) * 240;
        int by = 435 + (i / 3) * 85;
        bool act = (cfg.mode == i);
        bool hov = in_box(cur_x, cur_y, bx, by, 225, 68);
        draw_rect(bx, by, 225, 68, act ? 32 : (hov ? 26 : 20), act ? 48 : (hov ? 34 : 25), act ? 75 : (hov ? 52 : 38));
        if (act) draw_rect(bx, by, 225, 4, 0, 240, 255);
        draw_text(modes[i], bx + 14, by + 24, 2, act ? 0 : 210, act ? 245 : 220, act ? 255 : 235);
    }

    char buf[64];
    snprintf(buf, sizeof(buf), "SPEED: %d", cfg.speed);
    draw_text(buf, 160, 650, 3, 210, 220, 235);
    draw_rect(160, 695, 700, 30, 30, 36, 52);
    draw_rect(160, 695, 700 * cfg.speed / 10, 30, 0, 240, 255);

    snprintf(buf, sizeof(buf), "BRIGHTNESS: %d%%", cfg.brightness);
    draw_text(buf, 160, 755, 3, 210, 220, 235);
    draw_rect(160, 800, 700, 30, 30, 36, 52);
    draw_rect(160, 800, 700 * cfg.brightness / 100, 30, 138, 43, 226);

    draw_rect(970, 165, 840, 770, 16, 20, 32);
    draw_rect(970, 165, 840, 3, 138, 43, 226);
    draw_text("SPECTRUM MATRIX (CLICK OR DRAG)", 1030, 215, 3, 235, 242, 255);

    for (int y = 0; y < 180; y += 4) {
        for (int x = 0; x < 360; x += 4) {
            int r, g, b;
            hsv((float)x, 1.0f, (float)(180 - y) / 180.0f, &r, &g, &b);
            draw_rect(1030 + x * 2, 270 + y * 2, 8, 8, r, g, b);
        }
    }
    draw_rect(1030 + palette_x * 2 - 10, 270 + palette_y * 2 - 10, 24, 24, 255, 255, 255);
    draw_rect(1030 + palette_x * 2 - 5, 270 + palette_y * 2 - 5, 14, 14, cfg.r, cfg.g, cfg.b);

    for (int i = 0; i < 6; i++) {
        int bx = 1030 + (i % 3) * 245;
        int by = 680 + (i / 3) * 85;
        bool hov = in_box(cur_x, cur_y, bx, by, 230, 68);
        if (hov) draw_rect(bx - 4, by - 4, 238, 76, 255, 255, 255);
        draw_rect(bx, by, 230, 68, presets[i].r, presets[i].g, presets[i].b);
        int tc = (i >= 3) ? 15 : 255;
        draw_text(presets[i].name, bx + 16, by + 24, 2, tc, tc, tc);
    }

    snprintf(buf, sizeof(buf), "RGB: %d  %d  %d", cfg.r, cfg.g, cfg.b);
    draw_text(buf, 1030, 875, 3, 0, 240, 255);

    if (saved_banner) {
        draw_text("SAVED! READY FOR GAMES (CIRCLE TO EXIT)", 110, 985, 3, 0, 245, 150);
    } else {
        draw_text("L3: MOVE CURSOR   X: CLICK   CIRCLE: EXIT", 110, 985, 3, 150, 165, 190);
    }

    bool save_hov = in_box(cur_x, cur_y, 1380, 965, 430, 70);
    draw_rect(1380, 965, 430, 70, save_hov ? 0 : 20, save_hov ? 220 : 160, save_hov ? 255 : 200);
    draw_text("SAVE & SYNC (X)", 1445, 988, 3, 10, 12, 20);

    draw_rect(cur_x - 14, cur_y - 2, 28, 4, 255, 255, 255);
    draw_rect(cur_x - 2, cur_y - 14, 4, 28, 255, 255, 255);
    draw_rect(cur_x - 5, cur_y - 5, 10, 10, 0, 240, 255);
}

static OrbisPadColor effect_color(uint32_t tick) {
    OrbisPadColor c = { cfg.r, cfg.g, cfg.b, 0 };
    float t = (float)tick / 60.0f;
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
        float k = ((tick * cfg.speed / 30) % 2 == 0) ? 1.0f : 0.25f;
        c.r = (uint8_t)(c.r * k); c.g = (uint8_t)(c.g * k); c.b = (uint8_t)(c.b * k);
    }
    c.r = c.r * cfg.brightness / 100;
    c.g = c.g * cfg.brightness / 100;
    c.b = c.b * cfg.brightness / 100;
    return c;
}

int main(void) {
    set_lock(true);
    load_config();

    if (SDL_Init(SDL_INIT_VIDEO | SDL_INIT_JOYSTICK) != 0) {
        set_lock(false);
        sceSystemServiceLoadExec("exit", NULL);
        return 0;
    }
    window = SDL_CreateWindow("Lightbar Studio (shcrypta)", SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED, W, H, SDL_WINDOW_FULLSCREEN);
    if (!window) window = SDL_CreateWindow("Lightbar Studio (shcrypta)", 0, 0, W, H, 0);
    renderer = SDL_CreateRenderer(window, -1, SDL_RENDERER_SOFTWARE);

    SDL_Joystick *joy = NULL;
    if (SDL_NumJoysticks() > 0) joy = SDL_JoystickOpen(0);

    int user = -1, handle = -1;
    if (sceUserServiceGetInitialUser(&user) == 0) handle = scePadGetHandle(user, 0, 0);

    uint32_t tick = 0;
    bool prev_cross = false;

    while (running) {
        SDL_Event ev;
        while (SDL_PollEvent(&ev)) {
            if (ev.type == SDL_QUIT) running = false;
            else if (ev.type == SDL_JOYDEVICEADDED && !joy) joy = SDL_JoystickOpen(ev.jdevice.which);
            else if (ev.type == SDL_MOUSEMOTION) {
                cur_x = clampi(ev.motion.x, 10, W - 10);
                cur_y = clampi(ev.motion.y, 10, H - 10);
            } else if (ev.type == SDL_MOUSEBUTTONDOWN) {
                handle_click(cur_x, cur_y, true);
            }
        }

        bool cross_down = false;
        if (joy) {
            SDL_JoystickUpdate();
            int ax = SDL_JoystickGetAxis(joy, 0);
            int ay = SDL_JoystickGetAxis(joy, 1);
            // Ruime deadzone van 10500 tegen stickdrift
            if (abs(ax) > 10500) {
                int dx = (ax > 0) ? (ax - 10500) / 1400 : (ax + 10500) / 1400;
                cur_x = clampi(cur_x + dx, 10, W - 10);
            }
            if (abs(ay) > 10500) {
                int dy = (ay > 0) ? (ay - 10500) / 1400 : (ay + 10500) / 1400;
                cur_y = clampi(cur_y + dy, 10, H - 10);
            }

            uint8_t hat = SDL_JoystickGetHat(joy, 0);
            if (hat & SDL_HAT_UP)    cur_y = clampi(cur_y - 7, 10, H - 10);
            if (hat & SDL_HAT_DOWN)  cur_y = clampi(cur_y + 7, 10, H - 10);
            if (hat & SDL_HAT_LEFT)  cur_x = clampi(cur_x - 7, 10, W - 10);
            if (hat & SDL_HAT_RIGHT) cur_x = clampi(cur_x + 7, 10, W - 10);

            cross_down = SDL_JoystickGetButton(joy, 0);
            if (SDL_JoystickGetButton(joy, 1)) running = false;
        }

        if (cross_down) handle_click(cur_x, cur_y, !prev_cross);
        prev_cross = cross_down;

        draw_ui(tick);

        if (handle < 0 && sceUserServiceGetInitialUser(&user) == 0) {
            handle = scePadGetHandle(user, 0, 0);
        }
        if (handle >= 0) {
            OrbisPadColor color = effect_color(++tick);
            // 4x snel na elkaar zetten per frame zodat SceShellCore hem niet overschrijft
            for (int w = 0; w < 4; w++) {
                scePadSetLightBar(handle, &color);
                sceKernelUsleep(2500);
            }
        }

        SDL_RenderPresent(renderer);
    }

    save_config();
    set_lock(false);
    if (joy) SDL_JoystickClose(joy);
    if (renderer) SDL_DestroyRenderer(renderer);
    if (window) SDL_DestroyWindow(window);
    SDL_Quit();
    sceSystemServiceLoadExec("exit", NULL);
    return 0;
}
