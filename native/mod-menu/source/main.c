// Start screen for SAMPI-NX: switches mods on and off, then starts smapi_nx.nro in the same session (full memory is kept).
#include "nav.h"
#include "lang.h"
#include "setup.h"
#include "ui.h"
#include <switch.h>
#include <stdio.h>
#include <string.h>
#include <unistd.h>
#define BASE "/switch/smapi-nx"
#define GAME "sdmc:" BASE "/smapi_nx.nro"

static Mods mods; static char say[300];

static int play(void)
{
    if (access(BASE "/smapi_nx.nro", F_OK)) snprintf(say, sizeof say, T("Não encontrei o jogo em " BASE "/smapi_nx.nro", "The game was not found: " BASE "/smapi_nx.nro"));
    else if (!envHasNextLoad()) snprintf(say, sizeof say, T("Este menu homebrew não consegue abrir outro aplicativo.", "This homebrew menu can't open another app."));
    // without SpaceCore, loading a farm hung while the background compile was running
    else if (mods_save(&mods, say, sizeof say) || setup_apply(BASE, mods_has(&mods, "spacechase0.SpaceCore"), say, sizeof say)) return 0;
    else if (R_FAILED(envSetNextLoad(GAME, "\"" GAME "\""))) snprintf(say, sizeof say, T("Não consegui abrir o jogo.", "Could not start the game."));
    else return 1;
    return 0;
}

// The language code is text in a number, like "pt-BR". English when the console doesn't answer.
static void console_language(void)
{
    u64 code = 0; char s[9] = ""; if (R_FAILED(setInitialize())) return;
    if (R_SUCCEEDED(setGetSystemLanguage(&code))) memcpy(s, &code, 8);
    setExit(); lang_set(s);
}

int main(void)
{
    console_language();
    mods_load(BASE "/game/Mods", &mods); Ui ui = { &mods, 0, setup_farms(BASE), say }; int dirty = 1, touching = 0, leaving = 0;
    PlFontData font; Result rc = plInitialize(PlServiceType_User);
    if (R_SUCCEEDED(rc)) rc = plGetSharedFontByType(&font, PlSharedFontType_Standard);
    if (R_FAILED(rc) || ui_init(font.address, font.size)) return 1;
    AppletType type = appletGetAppletType(); int blocked = type != AppletType_Application && type != AppletType_SystemApplication;
    const char *LOW = T("Pouca memória para jogar: segure R ao abrir um jogo para entrar no menu homebrew.", "Not enough memory to play: hold R while opening a game to enter the homebrew menu.");
    if (blocked) snprintf(say, sizeof say, "%s", LOW);
    padConfigureInput(1, HidNpadStyleSet_NpadStandard); PadState pad; padInitializeDefault(&pad); hidInitializeTouchScreen();
    Nav nav = {0};
    Framebuffer fb; if (R_FAILED(framebufferCreate(&fb, nwindowGetDefault(), UI_W, UI_H, PIXEL_FORMAT_RGBA_8888, 2))) return 1;
    framebufferMakeLinear(&fb);
    while (appletMainLoop()) {
        padUpdate(&pad); u64 down = padGetButtonsDown(&pad); int press = -1;
        u64 held = padGetButtons(&pad) | down; int step = nav_step(&nav, (held & HidNpadButton_AnyUp) != 0, (held & HidNpadButton_AnyDown) != 0);
        HidTouchScreenState touch = {0}; hidGetTouchScreenStates(&touch, 1);
        if (touch.count && !touching) { press = ui_item_at(&ui, touch.touches[0].x, touch.touches[0].y); if (press >= 0) ui.selected = press; }
        touching = touch.count > 0;
        if (down & HidNpadButton_B) { if (leaving || !mods_save(&mods, say, sizeof say)) break; leaving = dirty = 1; continue; } // a second press leaves without saving
        if (step && ui.selected + step >= 0 && ui.selected + step <= mods.count) { ui.selected += step; dirty = 1; }
        if (down & HidNpadButton_A) press = ui.selected;
        if (down & HidNpadButton_Plus) press = 0;
        if (press > 0) { mods_press(&mods, press - 1, say, sizeof say); dirty = 1; leaving = 0; }
        if (!press) { dirty = 1; mods.asked = -1; if (blocked) snprintf(say, sizeof say, "%s", LOW); else if (play()) break; }
        u32 stride; uint32_t *p = framebufferBegin(&fb, &stride);
        static uint32_t screen[UI_W * UI_H]; if (dirty) { ui_draw(&ui, screen, UI_W); dirty = 0; }
        for (int y = 0; y < UI_H; y++) __builtin_memcpy((char *)p + y * stride, screen + y * UI_W, UI_W * 4);
        framebufferEnd(&fb);
    }
    framebufferClose(&fb); plExit(); return 0;
}
