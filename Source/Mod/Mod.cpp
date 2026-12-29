#include "Mod/Mod.hpp"

#include "Game.hpp"
#include "Graphic/Text.hpp"
#include "Math/XYZ.hpp"
#include "Objects/Person.hpp"
#include "User/Settings.hpp"
#include "Utils/Input.hpp"

#include <algorithm>
#include <fstream>
#include <string>

extern SDL_Window* sdlwindow;
extern int kContextWidth;
extern int kContextHeight;
extern float screenwidth, screenheight;

namespace Mod
{
bool open = false;
bool god = false;
bool noclip = false;
float fov = 90;

static int tab = 0;
static int binding = 0;
static int godKey = SDL_SCANCODE_KP_1;
static int clipKey = SDL_SCANCODE_KP_2;
static int res = 2;
static XYZ flyPos;
static bool flying = false;
static int cap = 0;
static const int caps[] = { 60, 75, 120, 144, 165, 240, 0 };

static const int sizes[][2] = { { 1280, 720 }, { 1600, 900 }, { 1920, 1080 }, { 2560, 1440 } };
static const int sizeCount = 4;

static void save()
{
    std::ofstream f("mod.cfg");
    f << res << ' ' << usermousesensitivity << ' ' << fov << ' ' << godKey << ' ' << clipKey << ' ' << cap << '\n';
}

static void applyResolution()
{
    int w = sizes[res][0], h = sizes[res][1];
    SDL_SetWindowFullscreen(sdlwindow, 0);
    SDL_SetWindowBordered(sdlwindow, SDL_FALSE);
    SDL_SetWindowSize(sdlwindow, w, h);
    int d = std::max(0, SDL_GetWindowDisplayIndex(sdlwindow));
    SDL_SetWindowPosition(sdlwindow, SDL_WINDOWPOS_CENTERED_DISPLAY(d), SDL_WINDOWPOS_CENTERED_DISPLAY(d));
    SDL_GL_GetDrawableSize(sdlwindow, &w, &h);
    kContextWidth = w;
    kContextHeight = h;
    screenwidth = w;
    screenheight = h;
    Game::newscreenwidth = w;
    Game::newscreenheight = h;
}

void limit()
{
    static Uint64 next = 0;
    if (!caps[cap]) {
        return;
    }
    Uint64 rate = SDL_GetPerformanceFrequency();
    Uint64 frame = rate / caps[cap];
    Uint64 now = SDL_GetPerformanceCounter();
    if (now < next) {
        Uint32 ms = (Uint32)((next - now) * 1000 / rate);
        if (ms > 1) {
            SDL_Delay(ms - 1);
        }
        while (SDL_GetPerformanceCounter() < next) {
            SDL_Delay(0);
        }
        next += frame;
    } else {
        next = now + frame;
    }
}

void init()
{
    std::ifstream f("mod.cfg");
    int r, g, c;
    float s, v;
    if (f >> r >> s >> v >> g >> c) {
        res = std::min(std::max(r, 0), sizeCount - 1);
        usermousesensitivity = std::min(std::max(s, 0.1f), 3.0f);
        fov = std::min(std::max(v, 60.0f), 120.0f);
        godKey = g;
        clipKey = c;
        int l;
        if (f >> l) {
            cap = std::min(std::max(l, 0), 6);
        }
    }
    applyResolution();
}

static void setOpen(bool v)
{
    open = v;
    binding = 0;
    SDL_SetRelativeMouseMode(v ? SDL_FALSE : SDL_TRUE);
    SDL_ShowCursor(v ? 1 : 0);
    if (!v) {
        save();
    }
}

void input()
{
    bool u = Input::isKeyDown(SDL_SCANCODE_U), i = Input::isKeyDown(SDL_SCANCODE_I);
    if (u && i && (Input::isKeyPressed(SDL_SCANCODE_U) || Input::isKeyPressed(SDL_SCANCODE_I))) {
        setOpen(!open);
        return;
    }
    if (binding) {
        for (int k = 1; k < SDL_NUM_SCANCODES; k++) {
            if (Input::isKeyPressed(k)) {
                if (k != SDL_SCANCODE_ESCAPE) {
                    (binding == 1 ? godKey : clipKey) = k;
                }
                binding = 0;
                save();
                return;
            }
        }
        return;
    }
    if (open) {
        if (Input::isKeyPressed(SDL_SCANCODE_ESCAPE)) {
            setOpen(false);
        }
        return;
    }
    if (Input::isKeyPressed(godKey)) {
        god = !god;
    }
    if (Input::isKeyPressed(clipKey)) {
        noclip = !noclip;
    }
}

void protect()
{
    if ((!god && !noclip) || Person::players.empty()) {
        return;
    }
    Person& p = *Person::players[0];
    p.damage = 0;
    p.permanentdamage = 0;
    p.superpermanentdamage = 0;
    p.bloodloss = 0;
    p.bleeding = 0;
    p.deathbleeding = 0;
    p.dead = 0;
}

void fly(float dt)
{
    protect();
    if (!noclip || Person::players.empty()) {
        flying = false;
        return;
    }
    Person& p = *Person::players[0];
    if (!flying) {
        flyPos = p.coords;
        flying = true;
    }
    XYZ f, r;
    f = 0;
    f.z = -1;
    f = DoRotation(DoRotation(f, -Game::pitch, 0, 0), 0, -Game::yaw, 0);
    r = 0;
    r.x = 1;
    r = DoRotation(r, 0, -Game::yaw, 0);
    float step = 15 * dt;
    if (Input::isKeyDown(Game::forwardkey)) {
        flyPos = flyPos + f * step;
    }
    if (Input::isKeyDown(Game::backkey)) {
        flyPos = flyPos - f * step;
    }
    if (Input::isKeyDown(Game::rightkey)) {
        flyPos = flyPos + r * step;
    }
    if (Input::isKeyDown(Game::leftkey)) {
        flyPos = flyPos - r * step;
    }
    if (Input::isKeyDown(SDL_SCANCODE_SPACE)) {
        flyPos.y += step;
    }
    if (Input::isKeyDown(SDL_SCANCODE_LSHIFT)) {
        flyPos.y -= step;
    }
    p.skeleton.free = 0;
    p.coords = flyPos;
    p.velocity = 0;
}

static void box(float x, float y, float w, float h, float c, float a)
{
    glDisable(GL_TEXTURE_2D);
    glColor4f(c, c, c, a);
    glBegin(GL_QUADS);
    glVertex2f(x, y);
    glVertex2f(x + w, y);
    glVertex2f(x + w, y + h);
    glVertex2f(x, y + h);
    glEnd();
    glEnable(GL_TEXTURE_2D);
}

static void label(float x, float y, const std::string& s)
{
    glColor4f(1, 1, 1, 1);
    Game::text->glPrint(x, y, s, 1, 1, 640, 480);
}

static bool click = false;
static float mx = 0, my = 0;

static bool button(float x, float y, float w, const std::string& s, bool active = false)
{
    bool over = mx >= x && mx <= x + w && my >= y && my <= y + 26;
    box(x, y, w, 26, active ? .45f : (over ? .32f : .2f), 1);
    label(x + 8, y + 7, s);
    return over && click;
}

void draw()
{
    static bool wasDown = false;
    if (!open) {
        wasDown = true;
        return;
    }
    int x, y, w, h;
    bool down = SDL_GetMouseState(&x, &y) & SDL_BUTTON(SDL_BUTTON_LEFT);
    SDL_GetWindowSize(sdlwindow, &w, &h);
    mx = x * 640.f / w;
    my = 480 - y * 480.f / h;
    click = down && !wasDown && !binding;
    wasDown = down;

    glViewport(0, 0, screenwidth, screenheight);
    glMatrixMode(GL_PROJECTION);
    glPushMatrix();
    glLoadIdentity();
    glOrtho(0, 640, 0, 480, -1, 1);
    glMatrixMode(GL_MODELVIEW);
    glPushMatrix();
    glLoadIdentity();
    glPushAttrib(GL_ENABLE_BIT | GL_CURRENT_BIT | GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    glDisable(GL_DEPTH_TEST);
    glDisable(GL_CULL_FACE);
    glDisable(GL_LIGHTING);
    glDisable(GL_ALPHA_TEST);
    glDisable(GL_FOG);
    glDepthMask(0);
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);

    box(70, 80, 500, 320, .08f, .95f);
    const char* tabs[] = { "Settings", "More", "Author" };
    for (int i = 0; i < 3; i++) {
        if (button(80, 360 - i * 32, 110, tabs[i], tab == i)) {
            tab = i;
            click = false;
        }
    }

    if (tab == 0) {
        label(215, 367, "Mouse Sensitivity: " + std::to_string((int)(usermousesensitivity * 100 + .5f)) + "%");
        if (button(470, 360, 30, "-")) {
            usermousesensitivity = std::max(0.1f, usermousesensitivity - .1f);
        }
        if (button(510, 360, 30, "+")) {
            usermousesensitivity = std::min(3.0f, usermousesensitivity + .1f);
        }
        label(215, 327, "Resolution: " + std::to_string(sizes[res][0]) + "x" + std::to_string(sizes[res][1]));
        if (button(470, 320, 30, "<") && res > 0) {
            res--;
            applyResolution();
            save();
        }
        if (button(510, 320, 30, ">") && res < sizeCount - 1) {
            res++;
            applyResolution();
            save();
        }
        label(215, 287, "FOV: " + std::to_string((int)fov));
        if (button(470, 280, 30, "-")) {
            fov = std::max(60.0f, fov - 5);
        }
        if (button(510, 280, 30, "+")) {
            fov = std::min(120.0f, fov + 5);
        }
        label(215, 247, "FPS Limit: " + (caps[cap] ? std::to_string(caps[cap]) : std::string("OFF")));
        if (button(470, 240, 30, "<") && cap > 0) {
            cap--;
            save();
        }
        if (button(510, 240, 30, ">") && cap < 6) {
            cap++;
            save();
        }
    } else if (tab == 1) {
        if (button(215, 360, 180, std::string("God Mode: ") + (god ? "ON" : "OFF"), god)) {
            god = !god;
        }
        if (button(405, 360, 150, binding == 1 ? "..." : SDL_GetScancodeName((SDL_Scancode)godKey))) {
            binding = 1;
        }
        if (button(215, 320, 180, std::string("Noclip: ") + (noclip ? "ON" : "OFF"), noclip)) {
            noclip = !noclip;
        }
        if (button(405, 320, 150, binding == 2 ? "..." : SDL_GetScancodeName((SDL_Scancode)clipKey))) {
            binding = 2;
        }
    } else {
        label(215, 367, "HelmiPuh");
        if (button(215, 320, 330, "github.com/HelmiPuh")) {
            SDL_OpenURL("https://github.com/HelmiPuh");
        }
    }

    glPopAttrib();
    glPopMatrix();
    glMatrixMode(GL_PROJECTION);
    glPopMatrix();
    glMatrixMode(GL_MODELVIEW);
}
}
