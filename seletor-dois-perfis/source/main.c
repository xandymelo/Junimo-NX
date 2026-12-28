// Profile picker for SAMPI-NX: chooses the mods and saves, then starts smapi_nx.nro in the same session (full memory is kept).
#include "ui.h"
#include <switch.h>
#include <stdio.h>
#include <unistd.h>
#define BASE "/switch/smapi-nx"
#define GAME "sdmc:" BASE "/smapi_nx.nro"

int main(void)
{
    static Profiles list; static char error[256]; Ui ui = { &list, 0, NULL }; int start = 0, dirty = 1;
    profiles_load(BASE, &list); ui.selected = list.last;
    PlFontData font; Result rc = plInitialize(PlServiceType_User);
    if (R_SUCCEEDED(rc)) rc = plGetSharedFontByType(&font, PlSharedFontType_Standard);
    if (R_FAILED(rc) || ui_init(font.address, font.size)) return 1;
    AppletType type = appletGetAppletType();
    if (type != AppletType_Application && type != AppletType_SystemApplication) ui.message = "Pouca memória: segure R ao abrir um jogo para entrar no menu homebrew.";
    int blocked = ui.message != NULL;
    padConfigureInput(1, HidNpadStyleSet_NpadStandard); PadState pad; padInitializeDefault(&pad); hidInitializeTouchScreen();
    Framebuffer fb; if (R_FAILED(framebufferCreate(&fb, nwindowGetDefault(), UI_W, UI_H, PIXEL_FORMAT_RGBA_8888, 2))) return 1;
    framebufferMakeLinear(&fb);
    int touching = 0;
    while (appletMainLoop()) {
        padUpdate(&pad); u64 down = padGetButtonsDown(&pad); int go = 0;
        HidTouchScreenState touch = {0}; hidGetTouchScreenStates(&touch, 1);
        if (touch.count && !touching) { int i = ui_row_at(&ui, touch.touches[0].x, touch.touches[0].y); if (i >= 0) { go = i == ui.selected; ui.selected = i; dirty = 1; } }
        touching = touch.count > 0;
        if (down & (HidNpadButton_B | HidNpadButton_Plus)) break;
        if ((down & HidNpadButton_AnyUp) && ui.selected > 0) { ui.selected--; dirty = 1; }
        if ((down & HidNpadButton_AnyDown) && ui.selected < list.count - 1) { ui.selected++; dirty = 1; }
        if (((down & HidNpadButton_A) || go) && list.count && !blocked) {
            dirty = 1;
            if (access(BASE "/smapi_nx.nro", F_OK)) ui.message = "Não encontrei o jogo em " BASE "/smapi_nx.nro";
            else if (!envHasNextLoad()) ui.message = "Este menu homebrew não consegue abrir outro aplicativo.";
            else if (profiles_apply(BASE, &list.items[ui.selected], error, sizeof error)) ui.message = error;
            else if (R_FAILED(envSetNextLoad(GAME, "\"" GAME "\""))) ui.message = "Não consegui abrir o jogo.";
            else { start = 1; break; }
        }
        u32 stride; uint32_t *p = framebufferBegin(&fb, &stride);
        static uint32_t screen[UI_W * UI_H]; if (dirty) { ui_draw(&ui, screen, UI_W); dirty = 0; }
        for (int y = 0; y < UI_H; y++) __builtin_memcpy((char *)p + y * stride, screen + y * UI_W, UI_W * 4);
        framebufferEnd(&fb);
    }
    (void)start; framebufferClose(&fb); plExit(); return 0;
}
