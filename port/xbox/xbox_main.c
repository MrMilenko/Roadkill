/*
 * xbox_main.c: Roadkill's entry point on the original Xbox (port code). The XBE's folder is D:.
 * stderr goes to D:\roadkill.log; the game runs as on the desktop (src/app/tm2.c's main, renamed
 * roadkill_main by the Makefile); when it ends, or stops, the console goes back to the dashboard.
 */
#include <xtl.h>
#include <stdarg.h>
#include <float.h>
#include <stdio.h>
#include <string.h>

#include <SDL.h>

int roadkill_main(int argc, char** argv);

/* the kernel's memory counters (xboxkrnl MmQueryStatistics; GlobalMemoryStatus read wrong here) */
typedef struct {
    ULONG Length, TotalPhysicalPages, AvailablePages, VirtualMemoryBytesCommitted, VirtualMemoryBytesReserved,
        CachePagesCommitted, PoolPagesCommitted, StackPagesCommitted, ImagePagesCommitted;
} RkMmStats;
LONG __stdcall MmQueryStatistics(RkMmStats* s);

static void log_memory(const char* what)
{
    RkMmStats m;
    memset(&m, 0, sizeof m);
    m.Length = sizeof m;
    if (MmQueryStatistics(&m) < 0) { rk_log("%s: MmQueryStatistics failed", what); return; }
    rk_log("%s: %u KB free of %u KB (committed %u KB, pool %u KB, stacks %u KB, image %u KB)", what,
           (unsigned)m.AvailablePages * 4, (unsigned)m.TotalPhysicalPages * 4,
           (unsigned)(m.VirtualMemoryBytesCommitted >> 10), (unsigned)m.PoolPagesCommitted * 4,
           (unsigned)m.StackPagesCommitted * 4, (unsigned)m.ImagePagesCommitted * 4);
}

void rk_log(const char* fmt, ...)
{
    va_list ap;
    va_start(ap, fmt);
    fprintf(stderr, "roadkill: ");
    vfprintf(stderr, fmt, ap);
    fprintf(stderr, "\n");
    fflush(stderr);
    va_end(ap);
}

void rk_fatal(const char* fmt, ...)
{
    va_list ap;
    va_start(ap, fmt);
    fprintf(stderr, "roadkill: stopped: ");
    vfprintf(stderr, fmt, ap);
    fprintf(stderr, "\n");
    fflush(stderr);
    va_end(ap);
    Sleep(2000);
    XLaunchNewImage(NULL, NULL);   /* back to the dashboard */
}

/* compat/rk_xbox.h: the window keeps the console's video mode size */
struct SDL_Window;
void rk_SDL_SetWindowSize(struct SDL_Window* w, int x, int y) { (void)w; (void)x; (void)y; }
void rk_SDL_SetWindowPosition(struct SDL_Window* w, int x, int y) { (void)w; (void)x; (void)y; }
int rk_SDL_SetWindowFullscreen(struct SDL_Window* w, unsigned flags) { (void)w; (void)flags; return 0; }

/* The pad as keys, for what the game does only by keyboard. While driving (the game's car update
 * ran in the last quarter second: rt_world_updates) the pad is the game's joystick and only
 * START presses a key, Esc, the original's pause. In the menus and the pause screen: the d-pad is
 * the arrow keys, A / START Enter, B / BACK Esc. */
#include "rt/rt.h"
void win32_keys_virtual(int sc, int down);
void w32_device_mouse(int32_t x, int32_t y, int left);
void dx_sdl_redraw(void);
void xbox_pad_keys(void)
{
    static SDL_GameController* pad;
    static const struct { SDL_GameControllerButton b; SDL_Scancode sc; } menu[] = {
        {SDL_CONTROLLER_BUTTON_DPAD_UP, SDL_SCANCODE_UP}, {SDL_CONTROLLER_BUTTON_DPAD_DOWN, SDL_SCANCODE_DOWN},
        {SDL_CONTROLLER_BUTTON_DPAD_LEFT, SDL_SCANCODE_LEFT}, {SDL_CONTROLLER_BUTTON_DPAD_RIGHT, SDL_SCANCODE_RIGHT},
        {SDL_CONTROLLER_BUTTON_A, SDL_SCANCODE_RETURN}, {SDL_CONTROLLER_BUTTON_START, SDL_SCANCODE_RETURN},
        {SDL_CONTROLLER_BUTTON_B, SDL_SCANCODE_ESCAPE}, {SDL_CONTROLLER_BUTTON_BACK, SDL_SCANCODE_ESCAPE},
    };
    static const struct { SDL_GameControllerButton b; SDL_Scancode sc; } driving[] = {
        {SDL_CONTROLLER_BUTTON_START, SDL_SCANCODE_ESCAPE},
    };
    static uint8_t held[SDL_NUM_SCANCODES];
    static uint32_t last_world, last_world_ms;
    uint8_t now[SDL_NUM_SCANCODES];
    size_t i;
    int drive;
    uint32_t t = SDL_GetTicks();
    if (rt_world_updates != last_world) { last_world = rt_world_updates; last_world_ms = t; }
    drive = last_world_ms && t - last_world_ms < 250;
    if (!SDL_WasInit(SDL_INIT_GAMECONTROLLER)) return;
    if (!pad || !SDL_GameControllerGetAttached(pad)) {
        int j;
        pad = NULL;
        for (j = 0; j < SDL_NumJoysticks() && !pad; j++)
            if (SDL_IsGameController(j)) pad = SDL_GameControllerOpen(j);
        if (!pad) return;
    }
    SDL_GameControllerUpdate();
    memset(now, 0, sizeof now);
    if (!drive) {
        /* The pad is the mouse in the menus (the network screens are the PC's mouse driven
         * dialogs), as in the Fallout 2 Xbox port: the left stick moves the cursor and A is the
         * left button while it shows; they go straight to the host's mouse (w32_device_mouse), no
         * input events made up. A d-pad press or 4 s without moving hides it, and A is Enter
         * again. */
        extern int xbox_cursor_x, xbox_cursor_y, xbox_cursor_on;
        static uint32_t last_t, moved_t;
        static float fx = 320, fy = 240;
        static int a_held;
        int ax = SDL_GameControllerGetAxis(pad, SDL_CONTROLLER_AXIS_LEFTX);
        int ay = SDL_GameControllerGetAxis(pad, SDL_CONTROLLER_AXIS_LEFTY);
        int a = SDL_GameControllerGetButton(pad, SDL_CONTROLLER_BUTTON_A);
        int dpad = SDL_GameControllerGetButton(pad, SDL_CONTROLLER_BUTTON_DPAD_UP) ||
                   SDL_GameControllerGetButton(pad, SDL_CONTROLLER_BUTTON_DPAD_DOWN) ||
                   SDL_GameControllerGetButton(pad, SDL_CONTROLLER_BUTTON_DPAD_LEFT) ||
                   SDL_GameControllerGetButton(pad, SDL_CONTROLLER_BUTTON_DPAD_RIGHT);
        float dt = last_t ? (t - last_t) / 1000.0f : 0;
        last_t = t;
        if (dt > 0.1f) dt = 0.1f;
        if (ax > 7000 || ax < -7000 || ay > 7000 || ay < -7000) {
            float vx = ax / 32767.0f, vy = ay / 32767.0f;
            /* faster the further the stick goes: up to 600 game pixels a second */
            fx += vx * (vx < 0 ? -vx : vx) * 600 * dt;
            fy += vy * (vy < 0 ? -vy : vy) * 600 * dt;
            fx = fx < 0 ? 0 : fx > 639 ? 639 : fx;
            fy = fy < 0 ? 0 : fy > 479 ? 479 : fy;
            if ((int)fx != xbox_cursor_x || (int)fy != xbox_cursor_y || !xbox_cursor_on) {
                xbox_cursor_x = (int)fx;
                xbox_cursor_y = (int)fy;
                if (!xbox_cursor_on) rk_log("cursor: on at %d,%d", (int)fx, (int)fy);
                xbox_cursor_on = 1;
                dx_sdl_redraw();   /* a menu waiting for input presents nothing: the cursor shows anyway */
            }
            moved_t = t;
        }
        if (xbox_cursor_on && !a_held && (dpad || t - moved_t > 4000)) {
            xbox_cursor_on = 0;
            dx_sdl_redraw();
        }
        if (xbox_cursor_on || a_held) {
            if (a != a_held) { moved_t = t; rk_log("cursor: A %s at %d,%d", a ? "down" : "up", xbox_cursor_x, xbox_cursor_y); }
            a_held = a;
            w32_device_mouse(xbox_cursor_x, xbox_cursor_y, a);
            for (i = 0; i < sizeof menu / sizeof menu[0]; i++)   /* the other buttons as keys; A is the click */
                if (menu[i].b != SDL_CONTROLLER_BUTTON_A && SDL_GameControllerGetButton(pad, menu[i].b)) now[menu[i].sc] = 1;
            goto keys;
        }
    }
    if (drive) {
        for (i = 0; i < sizeof driving / sizeof driving[0]; i++)
            if (SDL_GameControllerGetButton(pad, driving[i].b)) now[driving[i].sc] = 1;
    } else {
        for (i = 0; i < sizeof menu / sizeof menu[0]; i++)
            if (SDL_GameControllerGetButton(pad, menu[i].b)) now[menu[i].sc] = 1;
    }
keys:
    /* a key held when the mode changes is let go (a held A doesn't stay Enter into the match) */
    for (i = 0; i < SDL_NUM_SCANCODES; i++)
        if (now[i] != held[i]) { win32_keys_virtual((int)i, now[i]); held[i] = now[i]; }
}

/* every 5 s: the free memory, so a log that ends in a crash shows the trend before it */
static DWORD WINAPI memory_watch(LPVOID p)
{
    (void)p;
    for (;;) {
        Sleep(5000);
        log_memory("memory");
    }
}

/* a fault in the game is written to the log (XBDM can't be reached once the game's network is
 * up, so a crash would otherwise look like a freeze) */
LONG rk_crash_report(EXCEPTION_POINTERS* e)
{
    const EXCEPTION_RECORD* r = e->ExceptionRecord;
    const CONTEXT* c = e->ContextRecord;
    rk_log("CRASH: exception %08lx at %08lx (address %08lx)", (unsigned long)r->ExceptionCode,
           (unsigned long)(ULONG_PTR)r->ExceptionAddress,
           r->NumberParameters > 1 ? (unsigned long)r->ExceptionInformation[1] : 0ul);
    rk_log("CRASH: eax %08lx ebx %08lx ecx %08lx edx %08lx esi %08lx edi %08lx ebp %08lx esp %08lx",
           c->Eax, c->Ebx, c->Ecx, c->Edx, c->Esi, c->Edi, c->Ebp, c->Esp);
    {
        const ULONG* sp = (const ULONG*)c->Esp;
        int i;
        for (i = 0; i < 48; i += 8)
            rk_log("CRASH: stack %08lx %08lx %08lx %08lx %08lx %08lx %08lx %08lx", sp[i], sp[i + 1], sp[i + 2],
                   sp[i + 3], sp[i + 4], sp[i + 5], sp[i + 6], sp[i + 7]);
    }
    {
        /* the chain of calls: each frame's saved EBP and return address (frame pointers kept:
         * the Makefile's -fno-omit-frame-pointer), while they point into this thread's stack */
        const ULONG* fp = (const ULONG*)c->Ebp;
        ULONG lo = c->Esp, hi = lo + 0x100000;
        int depth;
        for (depth = 0; depth < 32 && (ULONG)fp >= lo && (ULONG)fp < hi && !((ULONG)fp & 3); depth++) {
            rk_log("CRASH: frame %2d return %08lx", depth, fp[1]);
            if (fp[0] <= (ULONG)fp) break;
            fp = (const ULONG*)fp[0];
        }
    }
    return EXCEPTION_EXECUTE_HANDLER;
}

void __cdecl main(void)
{
    static char* argv[] = {"D:\\default.xbe", NULL};
    /* doubles on the x87 rounded to 53 bits, as on Windows (floats are in SSE: the Makefile) */
    _controlfp(_PC_53, _MCW_PC);
    freopen("D:\\roadkill.log", "w", stderr);
    setvbuf(stderr, NULL, _IONBF, 0);   /* every line reaches the file, even when the console crashes */
    {
        const char* roadkill_version(void);
        rk_log("Roadkill %s (Xbox) starting", roadkill_version());
    }
    log_memory("memory at start");
    {
        DWORD id;
        HANDLE h = CreateThread(NULL, 0x4000, memory_watch, NULL, 0, &id);
        if (h) CloseHandle(h);
    }
    /* the network: XNet's DHCP runs while the game loads (xbox_net.c) */
    {
        void xbox_net_start(void);
        xbox_net_start();
    }
    /* SDL's video up first, so the screen mode is the game's 480 lines (xbox_screen.c) */
    {
        void xbox_screen_mode(void);
        if (SDL_InitSubSystem(SDL_INIT_VIDEO) == 0) xbox_screen_mode();
        else rk_log("SDL video: %s", SDL_GetError());
    }
    /* the console's screen is the game's 640 x 480: no window scale (roadkill.ini can't change it) */
    rk_setenv("TM2_SCALE", "1", 1);
    /* test builds: the network provider's log on (the per-peer stats every few seconds) */
    rk_setenv("TM2_NET_LOG", "1", 0);
    __try {
        roadkill_main(1, argv);
    } __except (rk_crash_report(GetExceptionInformation())) {
        Sleep(3000);
    }
    rk_log("the game ended");
    fflush(stderr);
    XLaunchNewImage(NULL, NULL);
}
