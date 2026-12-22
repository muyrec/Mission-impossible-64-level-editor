// MI64 Level Editor: window, OpenGL, Dear ImGui and the main loop.
#include "app.h"
#include <SDL.h>
#include <SDL_opengl.h>
#include <cmath>
#include <cstdio>
#include <fstream>
#include <sstream>
#include "imgui.h"
#include "imgui_impl_opengl2.h"
#include "imgui_impl_sdl2.h"
#include "fonts.inc"
#ifdef _WIN32
#include <windows.h>
#include <shellapi.h>
#endif

namespace app {
Fonts F;
float uiScale = 1;
struct Rect3 { int x = 0, y = 0, w = 0, h = 0; bool on = false; };
Rect3 g_r3;
int r3x = 0, r3y = 0;
void set3dRect(int x, int y, int w, int h, bool on) { g_r3 = {x, y, w, h, on}; r3x = x; r3y = y; }
ImVec2 worldToScreen2d(double x, double z);
bool worldToScreen3d(double x, double y, double z, float& sx, float& sy);
void setCam3d(double tx, double ty, double tz, double dist, double yaw, double pitch);
}
using namespace app;
void mi64_imgui_assert(const char* expr, const char* file, int line) {
    static int n = 0; if (n++ > 50) return;
    std::string s = std::string(file) + ":" + std::to_string(line) + " " + expr + "\n";
    fputs(s.c_str(), stderr);
    if (FILE* f = fopen((configDir() + "/imgui_errors.txt").c_str(), "a")) { fputs(s.c_str(), f); fclose(f); }
}

// ---------- test automation (MI64_AUTOTEST=<script>): drives the real UI with SDL events ----------
struct Auto { std::vector<std::string> cmds; size_t i = 0; int wait = 0; bool on = false; };
static Auto A;
static void saveShot(const std::string& path, int w, int h) {
    std::vector<uint8_t> px((size_t)w * h * 3); glPixelStorei(GL_PACK_ALIGNMENT, 1);
    glReadBuffer(GL_BACK); glReadPixels(0, 0, w, h, GL_RGB, GL_UNSIGNED_BYTE, px.data());
    int rowb = (w * 3 + 3) & ~3; std::vector<uint8_t> f(54 + (size_t)rowb * h, 0);
    auto p32 = [&](int o, uint32_t v) { memcpy(&f[o], &v, 4); };
    f[0] = 'B'; f[1] = 'M'; p32(2, (uint32_t)f.size()); p32(10, 54); p32(14, 40); p32(18, w); p32(22, h); f[26] = 1; f[28] = 24;
    for (int y = 0; y < h; y++) for (int x = 0; x < w; x++) { uint8_t* s = &px[((size_t)y * w + x) * 3]; uint8_t* d = &f[54 + (size_t)y * rowb + x * 3]; d[0] = s[2]; d[1] = s[1]; d[2] = s[0]; }
    writeFile(path, f.data(), f.size());
}
static void pushMouse(int x, int y, int type, int button = SDL_BUTTON_LEFT) {
    SDL_Event e{}; if (type == SDL_MOUSEMOTION) { e.type = SDL_MOUSEMOTION; e.motion.x = x; e.motion.y = y; e.motion.windowID = 1; if (SDL_GetMouseState(nullptr, nullptr)) e.motion.state = SDL_BUTTON_LMASK; }
    else { e.type = type; e.button.x = x; e.button.y = y; e.button.button = button; e.button.state = type == SDL_MOUSEBUTTONDOWN ? SDL_PRESSED : SDL_RELEASED; e.button.clicks = 1; e.button.windowID = 1; }
    SDL_PushEvent(&e);
}
// returns true when the program should quit
static bool runAuto(int w, int h) {
    if (!A.on) return false;
    if (A.wait > 0) { A.wait--; return false; }
    while (A.i < A.cmds.size()) {
        std::istringstream is(A.cmds[A.i++]); std::string c; is >> c;
        if (c.empty() || c[0] == '#') continue;
        if (c == "wait") { is >> A.wait; return false; }
        if (c == "shot") { std::string p; is >> p; saveShot(p, w, h); continue; }
        if (c == "rom") { std::string p, err; std::getline(is, p); p = p.substr(1); if (!openRom(p, err)) fprintf(stderr, "rom: %s\n", err.c_str()); A.wait = 2; return false; }
        if (c == "move") { int x, y; is >> x >> y; pushMouse(x, y, SDL_MOUSEMOTION); A.wait = 2; return false; }
        if (c == "click") { int x, y; std::string b; is >> x >> y >> b; int btn = b == "right" ? SDL_BUTTON_RIGHT : SDL_BUTTON_LEFT;
            pushMouse(x, y, SDL_MOUSEMOTION); pushMouse(x, y, SDL_MOUSEBUTTONDOWN, btn); A.cmds.insert(A.cmds.begin() + A.i, "_up " + std::to_string(x) + " " + std::to_string(y) + " " + std::to_string(btn)); A.wait = 2; return false; }
        if (c == "_up") { int x, y, b; is >> x >> y >> b; pushMouse(x, y, SDL_MOUSEBUTTONUP, b); A.wait = 2; return false; }
        if (c == "dblclick") { int x, y; is >> x >> y; for (int k = 1; k <= 2; k++) { SDL_Event e{}; e.type = SDL_MOUSEBUTTONDOWN; e.button.x = x; e.button.y = y; e.button.button = 1; e.button.state = SDL_PRESSED; e.button.clicks = k; e.button.windowID = 1; SDL_PushEvent(&e); e.type = SDL_MOUSEBUTTONUP; e.button.state = SDL_RELEASED; SDL_PushEvent(&e); } A.wait = 2; return false; }
        if (c == "drag") { int x0, y0, x1, y1; std::string b; is >> x0 >> y0 >> x1 >> y1 >> b; int btn = b == "right" ? SDL_BUTTON_RIGHT : SDL_BUTTON_LEFT;
            pushMouse(x0, y0, SDL_MOUSEMOTION); pushMouse(x0, y0, SDL_MOUSEBUTTONDOWN, btn);
            for (int k = 1; k <= 8; k++) A.cmds.insert(A.cmds.begin() + A.i + k - 1, "move " + std::to_string(x0 + (x1 - x0) * k / 8) + " " + std::to_string(y0 + (y1 - y0) * k / 8));
            A.cmds.insert(A.cmds.begin() + A.i + 8, "_up " + std::to_string(x1) + " " + std::to_string(y1) + " " + std::to_string(btn)); A.wait = 2; return false; }
        if (c == "wheel") { int x, y, d; is >> x >> y >> d; pushMouse(x, y, SDL_MOUSEMOTION); SDL_Event e{}; e.type = SDL_MOUSEWHEEL; e.wheel.y = d; e.wheel.preciseY = (float)d; e.wheel.windowID = 1; SDL_PushEvent(&e); A.wait = 2; return false; }
        if (c == "key") {   // key name, optionally "ctrl+" in front
            std::string k; is >> k; Uint16 mod = 0; if (k.rfind("ctrl+", 0) == 0) { mod = KMOD_LCTRL; k = k.substr(5); }
            SDL_Event e{};
            if (mod) { e.type = SDL_KEYDOWN; e.key.keysym.sym = SDLK_LCTRL; e.key.keysym.scancode = SDL_SCANCODE_LCTRL; e.key.keysym.mod = mod; e.key.state = SDL_PRESSED; e.key.windowID = 1; SDL_PushEvent(&e); }
            SDL_Keycode kc = SDL_GetKeyFromName(k.c_str()); e = SDL_Event{}; e.type = SDL_KEYDOWN; e.key.keysym.sym = kc; e.key.keysym.scancode = SDL_GetScancodeFromKey(kc); e.key.keysym.mod = mod; e.key.state = SDL_PRESSED; e.key.windowID = 1; SDL_PushEvent(&e);
            e.type = SDL_KEYUP; e.key.state = SDL_RELEASED; SDL_PushEvent(&e);
            if (mod) { e = SDL_Event{}; e.type = SDL_KEYUP; e.key.keysym.sym = SDLK_LCTRL; e.key.keysym.scancode = SDL_SCANCODE_LCTRL; e.key.state = SDL_RELEASED; e.key.windowID = 1; SDL_PushEvent(&e); }
            A.wait = 3; return false; }
        if (c == "type") { std::string t; std::getline(is, t); t = t.substr(1); ImGui::GetIO().AddInputCharactersUTF8(t.c_str()); A.wait = 2; return false; }
        if (c == "export") { std::string p; is >> p; std::string t = patchText(); writeFile(p, t.data(), t.size()); continue; }
        // in world coordinates: clickw/dragw on the 2D map, click3/drag3 in the 3D view, cam3 places the 3D camera
        if (c == "clickw" || c == "dragw") { double x, z, x2 = 0, z2 = 0; is >> x >> z; if (c == "dragw") is >> x2 >> z2; ImVec2 a = worldToScreen2d(x, z);
            std::string cmd = c == "clickw" ? "click " + std::to_string((int)a.x) + " " + std::to_string((int)a.y) : ""; if (c == "dragw") { ImVec2 b = worldToScreen2d(x2, z2); cmd = "drag " + std::to_string((int)a.x) + " " + std::to_string((int)a.y) + " " + std::to_string((int)b.x) + " " + std::to_string((int)b.y); }
            A.cmds.insert(A.cmds.begin() + A.i, cmd); continue; }
        if (c == "click3" || c == "drag3") { double x, y, z, x2 = 0, y2 = 0, z2 = 0; is >> x >> y >> z; if (c == "drag3") is >> x2 >> y2 >> z2; float sx = 0, sy = 0, tx = 0, ty = 0;
            if (!worldToScreen3d(x, y, z, sx, sy)) { fprintf(stderr, "click3: off screen\n"); continue; }
            std::string cmd = "click " + std::to_string((int)sx) + " " + std::to_string((int)sy);
            if (c == "drag3") { worldToScreen3d(x2, y2, z2, tx, ty); cmd = "drag " + std::to_string((int)sx) + " " + std::to_string((int)sy) + " " + std::to_string((int)tx) + " " + std::to_string((int)ty); }
            A.cmds.insert(A.cmds.begin() + A.i, cmd); continue; }
        if (c == "cam3") { double a[6]; for (double& v : a) is >> v; setCam3d(a[0], a[1], a[2], a[3], a[4], a[5]); A.wait = 2; return false; }
        if (c == "quit") return true;
    }
    return false;
}

#ifdef _WIN32
int WINAPI WinMain(HINSTANCE, HINSTANCE, LPSTR, int) {
    int argc = __argc; char** argvA = __argv; (void)argvA;
    std::vector<std::string> args;
    { int n; LPWSTR* wa = CommandLineToArgvW(GetCommandLineW(), &n); for (int i = 0; i < n; i++) { int m = WideCharToMultiByte(CP_UTF8, 0, wa[i], -1, nullptr, 0, nullptr, nullptr); std::string s(m, 0); WideCharToMultiByte(CP_UTF8, 0, wa[i], -1, &s[0], m, nullptr, nullptr); s.resize(m - 1); args.push_back(s); } LocalFree(wa); }
    (void)argc;
#else
int main(int argc, char** argv) {
    std::vector<std::string> args(argv, argv + argc);
#endif
    SDL_SetHint(SDL_HINT_WINDOWS_DPI_AWARENESS, "permonitorv2");
    SDL_SetHint(SDL_HINT_MOUSE_FOCUS_CLICKTHROUGH, "1");
    if (SDL_Init(SDL_INIT_VIDEO | SDL_INIT_TIMER) != 0) {
        SDL_ShowSimpleMessageBox(SDL_MESSAGEBOX_ERROR, "MI64 Level Editor", SDL_GetError(), nullptr); return 1;
    }
    SDL_GL_SetAttribute(SDL_GL_DOUBLEBUFFER, 1); SDL_GL_SetAttribute(SDL_GL_DEPTH_SIZE, 24); SDL_GL_SetAttribute(SDL_GL_STENCIL_SIZE, 0);
    float ddpi = 96; if (SDL_GetDisplayDPI(0, &ddpi, nullptr, nullptr) != 0 || ddpi < 48) ddpi = 96;
    uiScale = std::max(1.0f, std::min(3.0f, ddpi / 96.0f));
    if (const char* s = getenv("MI64_UI_SCALE")) uiScale = (float)atof(s);
    SDL_Rect usable{0, 0, 1280, 800}; SDL_GetDisplayUsableBounds(0, &usable);
    int ww = std::min((int)(1320 * uiScale), usable.w - 40), wh = std::min((int)(860 * uiScale), usable.h - 60);
    if (const char* s = getenv("MI64_WINDOW")) sscanf(s, "%dx%d", &ww, &wh);
    SDL_Window* win = SDL_CreateWindow("MI64 Level Editor", SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED, ww, wh, SDL_WINDOW_OPENGL | SDL_WINDOW_RESIZABLE | SDL_WINDOW_ALLOW_HIGHDPI);
    if (!win) { SDL_GL_SetAttribute(SDL_GL_DEPTH_SIZE, 16); win = SDL_CreateWindow("MI64 Level Editor", SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED, ww, wh, SDL_WINDOW_OPENGL | SDL_WINDOW_RESIZABLE | SDL_WINDOW_ALLOW_HIGHDPI); }
    if (!win) { SDL_ShowSimpleMessageBox(SDL_MESSAGEBOX_ERROR, "MI64 Level Editor", SDL_GetError(), nullptr); return 1; }
    SDL_SetWindowMinimumSize(win, 760, 520);
    SDL_GLContext gl = SDL_GL_CreateContext(win);
    if (!gl) { SDL_ShowSimpleMessageBox(SDL_MESSAGEBOX_ERROR, "MI64 Level Editor", (std::string("This computer's graphics driver can't open an OpenGL window: ") + SDL_GetError()).c_str(), win); return 1; }
    SDL_GL_MakeCurrent(win, gl); SDL_GL_SetSwapInterval(1);

    IMGUI_CHECKVERSION(); ImGui::CreateContext();
    ImGuiIO& io = ImGui::GetIO(); io.IniFilename = nullptr;
    static const ImWchar ranges[] = {0x0020, 0x00FF, 0x2010, 0x2027, 0x2030, 0x203A, 0x2190, 0x2199, 0x2212, 0x2212, 0};
    ImFontConfig fc; fc.FontDataOwnedByAtlas = false; fc.OversampleH = 2;
    auto add = [&](const unsigned char* d, size_t n, float px) { return io.Fonts->AddFontFromMemoryTTF((void*)d, (int)n, px * uiScale, &fc, ranges); };
    F.body = add(FONT_INTER, sizeof FONT_INTER, 15.5f);
    F.bold = add(FONT_INTER_SEMI, sizeof FONT_INTER_SEMI, 15.5f);
    F.small = add(FONT_INTER, sizeof FONT_INTER, 13.0f);
    F.title = add(FONT_RAJDHANI_BOLD, sizeof FONT_RAJDHANI_BOLD, 24.0f);
    F.big = add(FONT_RAJDHANI_BOLD, sizeof FONT_RAJDHANI_BOLD, 40.0f);
    F.mono = io.Fonts->AddFontDefault();
    ImGui_ImplSDL2_InitForOpenGL(win, gl); ImGui_ImplOpenGL2_Init();
    initUi();

    if (const char* t = getenv("MI64_AUTOTEST")) { std::ifstream f(t); std::string ln; while (std::getline(f, ln)) A.cmds.push_back(ln); A.on = true; }
    // a ROM given on the command line (or dropped on the program's icon), else the one chosen last time
    std::string romArg; for (size_t i = 1; i < args.size(); i++) if (args[i].size() && args[i][0] != '-') romArg = args[i];
    if (!A.on) { std::string err; std::string p = romArg.empty() ? settingGet("rom") : romArg; if (!p.empty()) openRom(p, err); }

    bool quit = false;
    while (!quit) {
        SDL_Event e;
        bool waitForEvents = !A.on && !(SDL_GetWindowFlags(win) & SDL_WINDOW_INPUT_FOCUS) && playingTag() < 0;
        if (waitForEvents && SDL_WaitEventTimeout(&e, 250)) { ImGui_ImplSDL2_ProcessEvent(&e); if (e.type == SDL_QUIT) quit = true; }
        while (SDL_PollEvent(&e)) {
            ImGui_ImplSDL2_ProcessEvent(&e);
            if (e.type == SDL_QUIT) quit = true;
            if (e.type == SDL_DROPFILE) { std::string err; if (!openRom(e.drop.file, err)) status = err; SDL_free(e.drop.file); }
        }
        int fw, fh; SDL_GL_GetDrawableSize(win, &fw, &fh);
        int lw, lh; SDL_GetWindowSize(win, &lw, &lh);
        ImGui_ImplOpenGL2_NewFrame(); ImGui_ImplSDL2_NewFrame(); ImGui::NewFrame();
        frame(lw, lh);
        ImGui::Render();
        glViewport(0, 0, fw, fh);
        glClearColor(0.02f, 0.03f, 0.086f, 1); glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
        if (g_r3.on) {
            float sx = (float)fw / lw, sy = (float)fh / lh;
            draw3d((int)(g_r3.x * sx), (int)(g_r3.y * sy), (int)(g_r3.w * sx), (int)(g_r3.h * sy), fh);
            glViewport(0, 0, fw, fh);
        }
        ImGui_ImplOpenGL2_RenderDrawData(ImGui::GetDrawData());
        if (runAuto(fw, fh)) quit = true;
        SDL_GL_SwapWindow(win);
    }
    stopSound();
    ImGui_ImplOpenGL2_Shutdown(); ImGui_ImplSDL2_Shutdown(); ImGui::DestroyContext();
    SDL_GL_DeleteContext(gl); SDL_DestroyWindow(win); SDL_Quit();
    return 0;
}
