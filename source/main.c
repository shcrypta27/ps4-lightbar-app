#include <stdio.h>
#include <stdint.h>
#include <stdbool.h>
#include <string.h>
#include <math.h>
#include <sys/stat.h>
#include <unistd.h>
#include <SDL.h>
#include <orbis/libkernel.h>
#include <orbis/Pad.h>
#include <orbis/UserService.h>

#define W 1920
#define H 1080
#define CFG "/data/GoldHEN/lightbar_config.ini"

enum { MODE_STATIC, MODE_RAINBOW, MODE_STROBE, MODE_BREATHING, MODE_POLICE, MODE_FADE, MODE_OFF, MODE_COUNT };
static const char *modes[MODE_COUNT] = {
    "STATIC COLOR", "SMOOTH RAINBOW", "FAST STROBE", "BREATHING PULSE",
    "POLICE FLASH", "COLOR FADE", "SYSTEM DEFAULT"
};

typedef struct { int mode, r, g, b, speed, brightness; } Config;
static Config cfg = { 0, 255, 40, 90, 5, 100 };

static const struct { const char *name; int r, g, b; } presets[] = {
    {"CRIMSON", 220, 20, 60}, {"BLUE", 20, 90, 255}, {"GREEN", 0, 200, 100},
    {"PURPLE", 150, 45, 230}, {"ORANGE", 255, 105, 20}, {"PINK", 255, 30, 140},
    {"CYAN", 0, 220, 255}, {"GOLD", 255, 190, 0}, {"WHITE", 255, 255, 255}
};

static int selected = 0, preset = 0, palette_x = 180, palette_y = 90;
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
    hsv((float)palette_x, 1.0f, (float)(180 - palette_y) / 180.0f, &cfg.r, &cfg.g, &cfg.b);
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
static void draw_ui(void) {
    draw_rect(0, 0, W, H, 18, 18, 22);
    draw_rect(0, 0, W, 10, cfg.r, cfg.g, cfg.b);
    draw_text("LIGHTBAR CUSTOMIZER", 90, 50, 6, 240, 245, 255);
    draw_text("DUALSHOCK 4 CONTROLLER STUDIO", 92, 105, 3, 150, 160, 180);

    draw_rect(90, 160, 650, 250, 32, 32, 38);
    draw_rect(105, 175, 620, 220, cfg.r * cfg.brightness / 100, cfg.g * cfg.brightness / 100, cfg.b * cfg.brightness / 100);
    draw_text("LIVE COLOR PREVIEW", 90, 425, 3, 210, 220, 235);

    draw_text("COLOR PALETTE (LEFT STICK)", 830, 160, 3, 210, 220, 235);
    for (int y = 0; y < 180; y += 3) {
        for (int x = 0; x < 360; x += 3) {
            int r, g, b;
            hsv((float)x, 1.0f, (float)(180 - y) / 180.0f, &r, &g, &b);
            draw_rect(830 + x * 2, 200 + y * 2, 6, 6, r, g, b);
        }
    }
    draw_rect(830 + palette_x * 2 - 8, 200 + palette_y * 2 - 8, 20, 20, 255, 255, 255);
    draw_rect(830 + palette_x * 2 - 4, 200 + palette_y * 2 - 4, 12, 12, 0, 0, 0);

    char buf[64];
    const char *row_names[7] = { "MODE", "RED", "GREEN", "BLUE", "SPEED", "BRIGHTNESS", "PRESET" };
    int vals[7] = { 0, cfg.r, cfg.g, cfg.b, cfg.speed, cfg.brightness, 0 };
    int maxs[7] = { 1, 255, 255, 255, 10, 100, 1 };

    for (int i = 0; i < 7; i++) {
        int y = 490 + i * 68;
        bool sel = (selected == i);
        if (sel) draw_rect(75, y - 10, 810, 52, 42, 46, 58);
        draw_text(row_names[i], 90, y, 3, sel ? 255 : 180, sel ? 255 : 190, sel ? 255 : 205);
        if (i == 0) {
            snprintf(buf, sizeof(buf), "< %s >", modes[cfg.mode]);
            draw_text(buf, 340, y, 3, cfg.r, cfg.g, cfg.b);
        } else if (i == 6) {
            snprintf(buf, sizeof(buf), "< %s >", presets[preset].name);
            draw_text(buf, 340, y, 3, presets[preset].r, presets[preset].g, presets[preset].b);
        } else {
            draw_rect(340, y + 2, 420, 22, 50, 50, 58);
            draw_rect(340, y + 2, 420 * vals[i] / maxs[i], 22, cfg.r, cfg.g, cfg.b);
            snprintf(buf, sizeof(buf), "%d", vals[i]);
            draw_text(buf, 780, y, 3, 240, 245, 255);
        }
    }

    draw_text("QUICK COLOR PRESETS", 960, 610, 3, 210, 220, 235);
    for (int i = 0; i < 9; i++) {
        int x = 960 + (i % 3) * 280;
        int y = 660 + (i / 3) * 95;
        if (preset == i) draw_rect(x - 6, y - 6, 252, 72, 255, 255, 255);
        draw_rect(x, y, 240, 60, presets[i].r, presets[i].g, presets[i].b);
        int tc = (i >= 6) ? 20 : 255;
        draw_text(presets[i].name, x + 15, y + 20, 3, tc, tc, tc);
    }

    draw_text("DPAD UP/DOWN: ROW   LEFT/RIGHT: ADJUST   LEFT STICK: PALETTE", 90, 985, 3, 160, 170, 190);
    if (saved_banner) {
        draw_text("SAVED TO GOLDHEN! (PRESS PS BUTTON OR CIRCLE TO EXIT)", 90, 1025, 3, 80, 240, 120);
    } else {
        draw_text("PRESS X: SAVE SETTINGS   CIRCLE: EXIT", 90, 1025, 3, 240, 200, 80);
    }
    SDL_RenderPresent(renderer);
}

static void adjust(int dir) {
    saved_banner = false;
    switch (selected) {
        case 0: cfg.mode = (cfg.mode + dir + MODE_COUNT) % MODE_COUNT; break;
        case 1: cfg.r = clampi(cfg.r + dir * 5, 0, 255); cfg.mode = MODE_STATIC; break;
        case 2: cfg.g = clampi(cfg.g + dir * 5, 0, 255); cfg.mode = MODE_STATIC; break;
        case 3: cfg.b = clampi(cfg.b + dir * 5, 0, 255); cfg.mode = MODE_STATIC; break;
        case 4: cfg.speed = clampi(cfg.speed + dir, 1, 10); break;
        case 5: cfg.brightness = clampi(cfg.brightness + dir * 5, 0, 100); break;
        case 6:
            preset = (preset + dir + 9) % 9;
            cfg.r = presets[preset].r; cfg.g = presets[preset].g; cfg.b = presets[preset].b;
            cfg.mode = MODE_STATIC;
            break;
    }
}

static OrbisPadColor effect_color(uint32_t tick) {
    OrbisPadColor c = { cfg.r, cfg.g, cfg.b, 0 };
    float t = (float)tick / 20.0f;
    if (cfg.mode == MODE_OFF) {
        c.r = c.g = c.b = 0;
    } else if (cfg.mode == MODE_RAINBOW || cfg.mode == MODE_STROBE || cfg.mode == MODE_FADE) {
        float mult = (cfg.mode == MODE_STROBE) ? 90.0f : (cfg.mode == MODE_FADE) ? 15.0f : 35.0f;
        float h = fmodf(t * mult * cfg.speed, 360.0f);
        int rr = 0, gg = 0, bb = 0;
        hsv(h, 1.0f, 1.0f, &rr, &gg, &bb);
        c.r = (uint8_t)rr; c.g = (uint8_t)gg; c.b = (uint8_t)bb;
        if (cfg.mode == MODE_STROBE && ((tick / 2) & 1)) { c.r = c.g = c.b = 0; }
    } else if (cfg.mode == MODE_BREATHING) {
        float k = (sinf(t * cfg.speed * 0.8f) + 1.0f) * 0.5f;
        c.r = (uint8_t)(c.r * k); c.g = (uint8_t)(c.g * k); c.b = (uint8_t)(c.b * k);
    } else if (cfg.mode == MODE_POLICE) {
        if ((tick / 4) & 1) { c.r = 255; c.g = 0; c.b = 0; }
        else { c.r = 0; c.g = 30; c.b = 255; }
    }
    c.r = c.r * cfg.brightness / 100;
    c.g = c.g * cfg.brightness / 100;
    c.b = c.b * cfg.brightness / 100;
    return c;
}

int main(void) {
    if (SDL_Init(SDL_INIT_VIDEO | SDL_INIT_JOYSTICK | SDL_INIT_GAMECONTROLLER) != 0) return 1;
    window = SDL_CreateWindow("Lightbar Customizer", SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED, W, H, SDL_WINDOW_FULLSCREEN);
    if (!window) window = SDL_CreateWindow("Lightbar Customizer", 0, 0, W, H, 0);
    renderer = SDL_CreateRenderer(window, -1, SDL_RENDERER_SOFTWARE);

    SDL_GameController *gc = NULL;
    for (int i = 0; i < SDL_NumJoysticks(); i++) {
        if (SDL_IsGameController(i)) { gc = SDL_GameControllerOpen(i); break; }
    }

    int user = -1, handle = -1;
    if (sceUserServiceGetInitialUser(&user) == 0) handle = scePadGetHandle(user, 0, 0);

    uint32_t tick = 0;
    while (running) {
        SDL_Event ev;
        while (SDL_PollEvent(&ev)) {
            if (ev.type == SDL_QUIT) running = false;
            else if (ev.type == SDL_CONTROLLERDEVICEADDED && !gc) {
                gc = SDL_GameControllerOpen(ev.cdevice.which);
            } else if (ev.type == SDL_CONTROLLERBUTTONDOWN) {
                switch (ev.cbutton.button) {
                    case SDL_CONTROLLER_BUTTON_DPAD_UP:    selected = (selected + 6) % 7; break;
                    case SDL_CONTROLLER_BUTTON_DPAD_DOWN:  selected = (selected + 1) % 7; break;
                    case SDL_CONTROLLER_BUTTON_DPAD_LEFT:  adjust(-1); break;
                    case SDL_CONTROLLER_BUTTON_DPAD_RIGHT: adjust(1); break;
                    case SDL_CONTROLLER_BUTTON_A:          save_config(); break;
                    case SDL_CONTROLLER_BUTTON_B:          running = false; break;
                }
            }
        }

        if (gc) {
            int lx = SDL_GameControllerGetAxis(gc, SDL_CONTROLLER_AXIS_LEFTX);
            int ly = SDL_GameControllerGetAxis(gc, SDL_CONTROLLER_AXIS_LEFTY);
            if (lx < -10000) { palette_x = clampi(palette_x - 4, 0, 359); apply_palette(); }
            if (lx >  10000) { palette_x = clampi(palette_x + 4, 0, 359); apply_palette(); }
            if (ly < -10000) { palette_y = clampi(palette_y - 4, 0, 179); apply_palette(); }
            if (ly >  10000) { palette_y = clampi(palette_y + 4, 0, 179); apply_palette(); }
        }

        if (handle < 0 && sceUserServiceGetInitialUser(&user) == 0) handle = scePadGetHandle(user, 0, 0);
        if (handle >= 0) {
            OrbisPadColor color = effect_color(++tick);
            scePadSetLightBar(handle, &color);
        }

        draw_ui();
        SDL_Delay(33);
    }

    save_config();
    if (handle >= 0) scePadResetLightBar(handle);
    if (gc) SDL_GameControllerClose(gc);
    if (renderer) SDL_DestroyRenderer(renderer);
    if (window) SDL_DestroyWindow(window);
    SDL_Quit();
    return 0;
}
