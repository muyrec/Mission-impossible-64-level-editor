// 3D view: the textured map, models, markers and collision boxes, drawn with OpenGL 1.1 (works on old drivers),
// with a map-style camera: left-drag grabs the ground, right-drag (or Shift+drag) turns and tilts, the wheel zooms
// toward the pointer, double-click zooms in; keys WASD/arrows move, Q/E turn, R/F tilt, +/- zoom, Home fits.
#include "app.h"
#include <SDL.h>
#include <SDL_opengl.h>
#include <algorithm>
#include <cmath>
#include "imgui.h"

#ifndef GL_CLAMP_TO_EDGE
#define GL_CLAMP_TO_EDGE 0x812F
#endif
#ifndef GL_MIRRORED_REPEAT
#define GL_MIRRORED_REPEAT 0x8370
#endif

namespace app {

bool v3helpShown = false;
static float S(float v) { return v * uiScale; }
static int glMajor = 1, glMinor = 1;
static void glVersion() { static bool done = false; if (done) return; done = true; const char* v = (const char*)glGetString(GL_VERSION); if (v) sscanf(v, "%d.%d", &glMajor, &glMinor); }
static bool glAtLeast(int a, int b) { glVersion(); return glMajor > a || (glMajor == a && glMinor >= b); }

static int pot(int v) { int p = 1; while (p < v) p <<= 1; return p; }
// RGBA texture with power-of-two sides (OpenGL 1.1 needs them); returns how much of it the image fills.
unsigned glTexture(const uint8_t* rgba, int w, int h, int wrapS, int wrapT, bool mip, float& us, float& vs) {
    int pw = pot(w), ph = pot(h);
    GLint maxSz = 1024; glGetIntegerv(GL_MAX_TEXTURE_SIZE, &maxSz);
    std::vector<uint8_t> buf;
    if (mip) {   // tiling textures: stretch to power-of-two sides so repeating still lines up
        pw = std::min(pw, (int)maxSz); ph = std::min(ph, (int)maxSz); buf.resize((size_t)pw * ph * 4);
        for (int y = 0; y < ph; y++) for (int x = 0; x < pw; x++) memcpy(&buf[((size_t)y * pw + x) * 4], rgba + ((size_t)(y * h / ph) * w + (x * w / pw)) * 4, 4);
        us = vs = 1;
    } else {     // pictures: pad with transparent pixels (halved first if the driver can't take one that big)
        std::vector<uint8_t> src(rgba, rgba + (size_t)w * h * 4);
        while (pw > maxSz || ph > maxSz) {
            int nw = std::max(1, w / 2), nh = std::max(1, h / 2); std::vector<uint8_t> d((size_t)nw * nh * 4);
            for (int y = 0; y < nh; y++) for (int x = 0; x < nw; x++) for (int c = 0; c < 4; c++)
                d[((size_t)y * nw + x) * 4 + c] = (src[((size_t)(2 * y) * w + 2 * x) * 4 + c] + src[((size_t)(2 * y) * w + std::min(w - 1, 2 * x + 1)) * 4 + c] + src[((size_t)std::min(h - 1, 2 * y + 1) * w + 2 * x) * 4 + c] + src[((size_t)std::min(h - 1, 2 * y + 1) * w + std::min(w - 1, 2 * x + 1)) * 4 + c] + 2) / 4;
            src.swap(d); w = nw; h = nh; pw = pot(w); ph = pot(h);
        }
        buf.assign((size_t)pw * ph * 4, 0);
        for (int y = 0; y < h; y++) memcpy(&buf[(size_t)y * pw * 4], src.data() + (size_t)y * w * 4, (size_t)w * 4);
        us = (float)w / pw; vs = (float)h / ph;
    }
    auto wrapMode = [](int m) -> GLint { if (m == 0) return GL_REPEAT; if (m == 1) return glAtLeast(1, 4) ? GL_MIRRORED_REPEAT : GL_REPEAT; return glAtLeast(1, 2) ? GL_CLAMP_TO_EDGE : GL_CLAMP; };
    GLuint t; glGenTextures(1, &t); glBindTexture(GL_TEXTURE_2D, t);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, mip ? GL_LINEAR_MIPMAP_LINEAR : GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, wrapMode(wrapS)); glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, wrapMode(wrapT));
    glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, pw, ph, 0, GL_RGBA, GL_UNSIGNED_BYTE, buf.data());
    if (mip) {   // mipmaps made here (box filter): gluBuild2DMipmaps would need another DLL
        int lw = pw, lh = ph, level = 0; std::vector<uint8_t> cur = buf;
        while (lw > 1 || lh > 1) {
            int nw = std::max(1, lw / 2), nh = std::max(1, lh / 2); std::vector<uint8_t> nx((size_t)nw * nh * 4);
            for (int y = 0; y < nh; y++) for (int x = 0; x < nw; x++) for (int c = 0; c < 4; c++) {
                int x0 = std::min(lw - 1, 2 * x), x1 = std::min(lw - 1, 2 * x + 1), y0 = std::min(lh - 1, 2 * y), y1 = std::min(lh - 1, 2 * y + 1);
                nx[((size_t)y * nw + x) * 4 + c] = (cur[((size_t)y0 * lw + x0) * 4 + c] + cur[((size_t)y0 * lw + x1) * 4 + c] + cur[((size_t)y1 * lw + x0) * 4 + c] + cur[((size_t)y1 * lw + x1) * 4 + c] + 2) / 4;
            }
            glTexImage2D(GL_TEXTURE_2D, ++level, GL_RGBA, nw, nh, 0, GL_RGBA, GL_UNSIGNED_BYTE, nx.data());
            cur.swap(nx); lw = nw; lh = nh;
        }
    }
    return t;
}

// ---------- GPU-side meshes ----------
struct GGroup { int tex = -1; bool alpha = false; std::vector<float> pos, col, uv; };
struct GMesh { std::vector<unsigned> tex; std::vector<bool> texAlpha; std::vector<GGroup> groups; double bbox[6]{}; };
static GMesh build(const Mesh& m) {
    GMesh g; memcpy(g.bbox, m.bbox, sizeof g.bbox);
    for (auto& t : m.textures) { float us, vs; g.tex.push_back(glTexture(t.rgba.data(), t.w, t.h, t.cms, t.cmt, true, us, vs)); g.texAlpha.push_back(t.alpha); }
    auto light = [](uint8_t c) { return std::min(1.0f, 0.32f + 1.35f * c / 255.0f); };
    for (auto& gr : m.groups) {
        GGroup G; G.tex = gr.tex; G.alpha = gr.tex >= 0 && m.textures[gr.tex].alpha; G.pos = gr.pos; G.col.resize(gr.col.size());
        float tint[3] = {1, 1, 1}; if (gr.tex < 0) { tint[0] = 0xb8 / 255.f; tint[1] = 0xc0 / 255.f; tint[2] = 0xd8 / 255.f; }
        for (size_t i = 0; i < gr.col.size(); i++) G.col[i] = light(gr.col[i]) * tint[i % 3];
        G.uv = gr.uv; g.groups.push_back(std::move(G));
    }
    return g;
}
static void drawMesh(const GMesh& g, bool cullFront) {
    if (cullFront) { glEnable(GL_CULL_FACE); glCullFace(GL_FRONT); } else glDisable(GL_CULL_FACE);
    glEnableClientState(GL_VERTEX_ARRAY); glEnableClientState(GL_COLOR_ARRAY);
    for (auto& G : g.groups) {
        if (G.pos.empty()) continue;
        if (G.tex >= 0) { glEnable(GL_TEXTURE_2D); glBindTexture(GL_TEXTURE_2D, g.tex[G.tex]); glEnableClientState(GL_TEXTURE_COORD_ARRAY); glTexCoordPointer(2, GL_FLOAT, 0, G.uv.data()); }
        else { glDisable(GL_TEXTURE_2D); glDisableClientState(GL_TEXTURE_COORD_ARRAY); }
        if (G.alpha) { glEnable(GL_ALPHA_TEST); glAlphaFunc(GL_GREATER, 0.4f); } else glDisable(GL_ALPHA_TEST);
        glVertexPointer(3, GL_FLOAT, 0, G.pos.data()); glColorPointer(3, GL_FLOAT, 0, G.col.data());
        glDrawArrays(GL_TRIANGLES, 0, (GLsizei)(G.pos.size() / 3));
    }
    glDisableClientState(GL_TEXTURE_COORD_ARRAY); glDisableClientState(GL_COLOR_ARRAY); glDisableClientState(GL_VERTEX_ARRAY);
    glDisable(GL_TEXTURE_2D); glDisable(GL_ALPHA_TEST); glDisable(GL_CULL_FACE);
}
static void freeMesh(GMesh& g) { if (!g.tex.empty()) glDeleteTextures((GLsizei)g.tex.size(), g.tex.data()); g.tex.clear(); g.groups.clear(); }

// marker shapes: unit sphere, cylinder (radius 0.18, height 1), cone (radius 0.55, height 1.6), with normals
struct Shape { std::vector<float> pos, nrm; };
static Shape sphere, stem, cone;
static void makeShapes() {
    if (!sphere.pos.empty()) return;
    auto tri = [](Shape& s, const float* a, const float* b, const float* c, const float* na, const float* nb, const float* nc) { for (int k = 0; k < 3; k++) { s.pos.push_back(a[k]); s.nrm.push_back(na[k]); } for (int k = 0; k < 3; k++) { s.pos.push_back(b[k]); s.nrm.push_back(nb[k]); } for (int k = 0; k < 3; k++) { s.pos.push_back(c[k]); s.nrm.push_back(nc[k]); } };
    const int W = 16, H = 12;
    auto sp = [&](int i, int j, float* o) { float th = (float)M_PI * j / H, ph = 2 * (float)M_PI * i / W; o[0] = std::sin(th) * std::cos(ph); o[1] = std::cos(th); o[2] = std::sin(th) * std::sin(ph); };
    for (int j = 0; j < H; j++) for (int i = 0; i < W; i++) { float a[3], b[3], c[3], d[3]; sp(i, j, a); sp(i + 1, j, b); sp(i + 1, j + 1, c); sp(i, j + 1, d); tri(sphere, a, c, b, a, c, b); tri(sphere, a, d, c, a, d, c); }
    for (int i = 0; i < 8; i++) {
        float a0 = 2 * (float)M_PI * i / 8, a1 = 2 * (float)M_PI * (i + 1) / 8, r = 0.18f;
        float p0[3] = {r * std::cos(a0), -0.5f, r * std::sin(a0)}, p1[3] = {r * std::cos(a1), -0.5f, r * std::sin(a1)}, q0[3] = {p0[0], 0.5f, p0[2]}, q1[3] = {p1[0], 0.5f, p1[2]};
        float n0[3] = {std::cos(a0), 0, std::sin(a0)}, n1[3] = {std::cos(a1), 0, std::sin(a1)}, up[3] = {0, 1, 0}, dn[3] = {0, -1, 0}, ct[3] = {0, 0.5f, 0}, cb[3] = {0, -0.5f, 0};
        tri(stem, p0, q1, p1, n0, n1, n1); tri(stem, p0, q0, q1, n0, n0, n1); tri(stem, ct, q1, q0, up, up, up); tri(stem, cb, p0, p1, dn, dn, dn);
    }
    for (int i = 0; i < 12; i++) {
        float a0 = 2 * (float)M_PI * i / 12, a1 = 2 * (float)M_PI * (i + 1) / 12, r = 0.55f;
        float p0[3] = {r * std::cos(a0), -0.8f, r * std::sin(a0)}, p1[3] = {r * std::cos(a1), -0.8f, r * std::sin(a1)}, tip[3] = {0, 0.8f, 0}, cb[3] = {0, -0.8f, 0};
        float n0[3] = {std::cos(a0) * 0.95f, 0.33f, std::sin(a0) * 0.95f}, n1[3] = {std::cos(a1) * 0.95f, 0.33f, std::sin(a1) * 0.95f}, dn[3] = {0, -1, 0};
        tri(cone, p0, tip, p1, n0, n0, n1); tri(cone, cb, p0, p1, dn, dn, dn);
    }
}
// Lambert-ish colour per vertex: hemisphere light, a sun from above, and some glow so markers stay readable.
static void drawShape(const Shape& s, unsigned rgb) {
    static std::vector<float> col; col.resize(s.pos.size());
    float r = ((rgb >> 16) & 255) / 255.f, g = ((rgb >> 8) & 255) / 255.f, b = (rgb & 255) / 255.f;
    float L[3] = {0.6f, 1.0f, 0.35f}; float ln = std::sqrt(L[0] * L[0] + L[1] * L[1] + L[2] * L[2]); for (float& v : L) v /= ln;
    for (size_t i = 0; i < s.nrm.size(); i += 3) {
        float d = std::max(0.f, s.nrm[i] * L[0] + s.nrm[i + 1] * L[1] + s.nrm[i + 2] * L[2]), hemi = 0.5f + 0.5f * s.nrm[i + 1];
        float k = std::min(1.2f, 0.35f + 0.55f * hemi + 0.6f * d);
        col[i] = std::min(1.f, r * k); col[i + 1] = std::min(1.f, g * k); col[i + 2] = std::min(1.f, b * k);
    }
    glEnableClientState(GL_VERTEX_ARRAY); glEnableClientState(GL_COLOR_ARRAY);
    glVertexPointer(3, GL_FLOAT, 0, s.pos.data()); glColorPointer(3, GL_FLOAT, 0, col.data());
    glDrawArrays(GL_TRIANGLES, 0, (GLsizei)(s.pos.size() / 3));
    glDisableClientState(GL_COLOR_ARRAY); glDisableClientState(GL_VERTEX_ARRAY);
}

// ---------- camera ----------
struct V3 { double x = 0, y = 0, z = 0; };
static struct Cam {
    V3 target; double dist = 5000, yaw = 0, pitch = 0.9, minDist = 60, maxDist = 4e5, fov = 55, nearZ = 20, farZ = 4e5, fogNear = 1e4, fogFar = 1e5;
    int w = 1, h = 1;
    double view[16], proj[16]; V3 pos;
    // animation
    bool anim = false; double t0 = 0, ms = 220; std::function<void(double)> fn;
} K;
static int mapLoaded = -1; static GMesh mapMesh; static double mapSize = 5000; static bool haveWater = false; static double wx0, wx1, wz0, wz1, wy;
static std::map<std::string, GMesh> models; static std::set<std::string> noModel;
static void update() {
    K.pitch = std::max(0.03, std::min(1.45, K.pitch)); K.dist = std::max(K.minDist, std::min(K.maxDist, K.dist));
    double sp = std::sin(K.pitch);
    K.pos = {K.target.x + K.dist * sp * std::sin(K.yaw), K.target.y + K.dist * std::cos(K.pitch), K.target.z + K.dist * sp * std::cos(K.yaw)};
    // look-at (camera looks from pos to target, up = +Y)
    double fx = K.target.x - K.pos.x, fy = K.target.y - K.pos.y, fz = K.target.z - K.pos.z, fl = std::sqrt(fx * fx + fy * fy + fz * fz); fx /= fl; fy /= fl; fz /= fl;
    double sx = fy * 0 - fz * 1, sy = fz * 0 - fx * 0, sz = fx * 1 - fy * 0; double sl = std::sqrt(sx * sx + sy * sy + sz * sz); if (sl < 1e-9) { sx = 1; sy = 0; sz = 0; sl = 1; } sx /= sl; sy /= sl; sz /= sl;
    double ux = sy * fz - sz * fy, uy = sz * fx - sx * fz, uz = sx * fy - sy * fx;
    double* m = K.view;
    m[0] = sx; m[4] = sy; m[8] = sz; m[12] = -(sx * K.pos.x + sy * K.pos.y + sz * K.pos.z);
    m[1] = ux; m[5] = uy; m[9] = uz; m[13] = -(ux * K.pos.x + uy * K.pos.y + uz * K.pos.z);
    m[2] = -fx; m[6] = -fy; m[10] = -fz; m[14] = (fx * K.pos.x + fy * K.pos.y + fz * K.pos.z);
    m[3] = 0; m[7] = 0; m[11] = 0; m[15] = 1;
    double f = 1 / std::tan(K.fov * M_PI / 360), a = (double)K.w / std::max(1, K.h), n = K.nearZ, fa = K.farZ;
    double* p = K.proj; for (int i = 0; i < 16; i++) p[i] = 0;
    p[0] = f / a; p[5] = f; p[10] = (fa + n) / (n - fa); p[11] = -1; p[14] = 2 * fa * n / (n - fa);
}
double camDist3d() { return K.dist; }
// ray from the camera through a point in the view (pixels from its top-left)
static void ray(double x, double y, V3& o, V3& d) {
    double nx = x / K.w * 2 - 1, ny = -(y / K.h) * 2 + 1, f = 1 / std::tan(K.fov * M_PI / 360), a = (double)K.w / std::max(1, K.h);
    double cx = nx * a / f, cy = ny / f;   // direction in camera space (looking down -z)
    const double* m = K.view;              // rows of the view matrix are the camera axes
    d = {cx * m[0] + cy * m[1] - m[2], cx * m[4] + cy * m[5] - m[6], cx * m[8] + cy * m[9] - m[10]};
    double l = std::sqrt(d.x * d.x + d.y * d.y + d.z * d.z); d.x /= l; d.y /= l; d.z /= l; o = K.pos;
}
static bool hitPlane(double x, double y, double h, V3& out) {
    V3 o, d; ray(x, y, o, d); if (std::fabs(d.y) < 1e-9) return false;
    double t = (h - o.y) / d.y; if (t < 0) return false;
    out = {o.x + d.x * t, o.y + d.y * t, o.z + d.z * t}; return true;
}
static bool ground(double x, double y, V3& out) {
    if (!hitPlane(x, y, K.target.y, out)) return false;
    double dx = out.x - K.pos.x, dy = out.y - K.pos.y, dz = out.z - K.pos.z;
    return std::sqrt(dx * dx + dy * dy + dz * dz) <= K.maxDist * 1.5;
}
static bool project(double x, double y, double z, float& sx, float& sy) {
    const double* v = K.view; const double* p = K.proj;
    double ex = v[0] * x + v[4] * y + v[8] * z + v[12], ey = v[1] * x + v[5] * y + v[9] * z + v[13], ez = v[2] * x + v[6] * y + v[10] * z + v[14];
    double cx = p[0] * ex, cy = p[5] * ey, cz = p[10] * ez + p[14], cw = -ez;
    if (cw <= 1e-6) return false; double nz = cz / cw; if (nz > 1) return false;
    sx = (float)((cx / cw + 1) / 2 * K.w); sy = (float)((1 - cy / cw) / 2 * K.h); return true;
}
static double now() { return SDL_GetTicks(); }
static void stopAnim() { K.anim = false; }
static void animate(std::function<void(double)> fn, double ms = 220) { K.fn = fn; K.t0 = now(); K.ms = ms; K.anim = true; }
static void stepAnim() { if (!K.anim) return; double k = std::min(1.0, (now() - K.t0) / K.ms), e = 1 - std::pow(1 - k, 3); K.fn(e); update(); if (k >= 1) K.anim = false; }
static void zoomAt(double x, double y, double f, bool smooth) {
    V3 w; bool ok = ground(x, y, w);
    if (smooth) {
        double d0 = K.dist; V3 t0 = K.target; double d1 = std::max(K.minDist, std::min(K.maxDist, d0 * f)); V3 t1 = t0;
        if (ok) { double k = 1 - d1 / d0; t1 = {t0.x + (w.x - t0.x) * k, t0.y + (w.y - t0.y) * k, t0.z + (w.z - t0.z) * k}; }
        animate([=](double k) { K.dist = d0 + (d1 - d0) * k; K.target = {t0.x + (t1.x - t0.x) * k, t0.y + (t1.y - t0.y) * k, t0.z + (t1.z - t0.z) * k}; }); return;
    }
    double d0 = K.dist; K.dist = std::max(K.minDist, std::min(K.maxDist, d0 * f));
    if (ok) { double k = 1 - K.dist / d0; K.target.x += (w.x - K.target.x) * k; K.target.y += (w.y - K.target.y) * k; K.target.z += (w.z - K.target.z) * k; }
    update();
}
static void turn(double a) { double y0 = K.yaw; animate([=](double k) { K.yaw = y0 + a * k; }); }
static void tilt(double a) { double p0 = K.pitch, p1 = std::max(0.03, std::min(1.45, p0 + a)); animate([=](double k) { K.pitch = p0 + (p1 - p0) * k; }); }
static void zoomC(double f) { zoomAt(K.w / 2.0, K.h / 2.0, f, true); }
static void topDown() { double p0 = K.pitch, p1 = p0 > 0.2 ? 0.03 : 0.9; animate([=](double k) { K.pitch = p0 + (p1 - p0) * k; }); }
static void north() { double y0 = std::fmod(K.yaw, 2 * M_PI); if (y0 > M_PI) y0 -= 2 * M_PI; if (y0 < -M_PI) y0 += 2 * M_PI; animate([=](double k) { K.yaw = y0 * (1 - k); }); }
static void nudge(double fx, double fz) { double k = K.dist * 0.08; K.target.x += (fx * std::cos(K.yaw) + fz * std::sin(K.yaw)) * k; K.target.z += (-fx * std::sin(K.yaw) + fz * std::cos(K.yaw)) * k; update(); }

// ---------- level data in 3D ----------
static bool loadMap() {
    if (cur < 0) return false;
    int m = D[cur].L->map;
    if (mapLoaded == m) return true;
    freeMesh(mapMesh); mapLoaded = -1; haveWater = false;
    const Mesh* M = mesh3d(m); if (!M) return false;
    mapMesh = build(*M); mapLoaded = m;
    double sx = M->bbox[3] - M->bbox[0], sz = M->bbox[5] - M->bbox[2]; mapSize = std::max({sx, sz, 1000.0});
    if (auto w = water(m)) {   // cover only the area where the map dips below the water line
        wy = *w; wx0 = 1e9; wx1 = -1e9; wz0 = 1e9; wz1 = -1e9;
        for (auto& g : M->groups) for (size_t i = 0; i < g.pos.size(); i += 3) if (g.pos[i + 1] < wy - 5) { wx0 = std::min(wx0, (double)g.pos[i]); wx1 = std::max(wx1, (double)g.pos[i]); wz0 = std::min(wz0, (double)g.pos[i + 2]); wz1 = std::max(wz1, (double)g.pos[i + 2]); }
        haveWater = wx1 > wx0;
    }
    fit3d();
    return true;
}
void fit3d() {
    if (mapLoaded < 0) return;
    const double* b = mapMesh.bbox; double cx = (b[0] + b[3]) / 2, cy = (b[1] + b[4]) / 2, cz = (b[2] + b[5]) / 2, s = mapSize;
    stopAnim(); K.target = {cx, cy, cz + s * 0.1}; K.dist = s * 0.98; K.yaw = 0; K.pitch = 0.93; K.minDist = std::max(40.0, s / 250); K.maxDist = s * 3;
    K.fogNear = s * 0.9; K.fogFar = s * 3.2; K.farZ = s * 8; K.nearZ = std::max(5.0, s / 2000);
    update();
}
void reset3d() { /* the map is loaded on first draw for the new level */ }
void refresh3d() {}
static const GMesh* modelMesh(const std::string& key) {
    auto f = models.find(key); if (f != models.end()) return &f->second;
    if (noModel.count(key)) return nullptr;
    const Mesh* m = model(key); if (!m) { noModel.insert(key); return nullptr; }
    return &(models[key] = build(*m));
}
static std::string chrKey(int id) { char b[16]; snprintf(b, sizeof b, "chr_%03d", id); return b; }

// marker sizes and heights, shared by drawing and picking
static double R, Hh;
static std::map<int, std::pair<double, double>> heads;   // placement -> marker heights (head, middle)
static std::map<int, double> tops() {
    std::map<int, double> top; EdLevel& l = D[cur];
    if (!showModels) return top;
    for (auto& p : l.pl) if (p.model) top[p.i] = 172;
    for (auto& q : l.props) {
        if (!q.p.place) continue;
        const GMesh* M = modelMesh(q.p.model); double h = q.p.dy + (M ? M->bbox[4] : 100);
        top[*q.p.place] = std::max(top.count(*q.p.place) ? top[*q.p.place] : 0.0, h);
    }
    return top;
}
static int pick3d(double x, double y) {
    EdLevel& l = D[cur]; int best = -1; double bd = 30 * uiScale;
    for (auto& p : l.pl) {
        if (hideCat.count(cat(p))) continue;
        auto f = heads.find(p.i); double hs[2] = {Hh, Hh / 2}; if (f != heads.end()) { hs[0] = f->second.first; hs[1] = f->second.second; }
        for (double hy : hs) { float sx, sy; if (!project(p.x, p.y + hy, p.z, sx, sy)) continue; double d = std::hypot(sx - x, sy - y); if (d < bd) { bd = d; best = p.i; } }
    }
    return best;
}

void draw3d(int x, int y, int w, int h, int fbh) {
    if (cur < 0) return;
    if (!loadMap()) return;
    makeShapes();
    K.w = std::max(1, w); K.h = std::max(1, h);
    // camera math uses window pixels; the GL viewport uses framebuffer pixels
    stepAnim(); update();
    glViewport(x, fbh - y - h, w, h); glEnable(GL_SCISSOR_TEST); glScissor(x, fbh - y - h, w, h);
    glClearColor(0.02f, 0.03f, 0.086f, 1); glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    glMatrixMode(GL_PROJECTION); glPushMatrix(); glLoadMatrixd(K.proj);
    glMatrixMode(GL_MODELVIEW); glPushMatrix(); glLoadMatrixd(K.view);
    glEnable(GL_DEPTH_TEST); glDepthFunc(GL_LEQUAL); glDepthMask(GL_TRUE); glDisable(GL_LIGHTING); glDisable(GL_BLEND);
    GLfloat fogc[4] = {0.02f, 0.03f, 0.086f, 1}; glEnable(GL_FOG); glFogi(GL_FOG_MODE, GL_LINEAR); glFogfv(GL_FOG_COLOR, fogc); glFogf(GL_FOG_START, (float)K.fogNear); glFogf(GL_FOG_END, (float)K.fogFar);
    glTexEnvi(GL_TEXTURE_ENV, GL_TEXTURE_ENV_MODE, GL_MODULATE);
    drawMesh(mapMesh, true);
    EdLevel& l = D[cur];
    // characters (body + held item, standing pose) and spawned props
    if (showModels && showPl) {
        for (auto& p : l.pl) {
            if (!p.model || hideCat.count(cat(p)) || isDel(l, p)) continue;
            glPushMatrix(); glTranslated(p.x, p.y, p.z); glRotated(p.ry, 0, 1, 0);
            if (const GMesh* M = modelMesh(chrKey(p.model->body))) drawMesh(*M, false);
            if (p.model->item) if (const GMesh* M = modelMesh(chrKey(*p.model->item))) drawMesh(*M, false);
            glPopMatrix();
        }
        for (auto& q : l.props) {
            if (l.dels.count(q.p.script)) continue;
            double px, py, pz, ry;
            if (q.p.place) { int pi = *q.p.place; if (pi < 0 || pi >= (int)l.pl.size()) continue; const EPl& P = l.pl[pi]; if (hideCat.count(cat(P))) continue; px = P.x + q.p.dx; py = P.y + q.p.dy; pz = P.z + q.p.dz; ry = P.ry; }
            else { px = q.p.x; py = q.p.y; pz = q.p.z; ry = q.p.ry; }
            const GMesh* M = modelMesh(q.p.model); if (!M) continue;
            glPushMatrix(); glTranslated(px, py, pz); glRotated(ry, 0, 1, 0); drawMesh(*M, false); glPopMatrix();
        }
    }
    // water
    if (haveWater) {
        glEnable(GL_BLEND); glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA); glDepthMask(GL_FALSE);
        glColor4f(0x2f / 255.f, 0x6f / 255.f, 0x9a / 255.f, 0.72f);
        glBegin(GL_QUADS); glVertex3d(wx0, wy, wz0); glVertex3d(wx1, wy, wz0); glVertex3d(wx1, wy, wz1); glVertex3d(wx0, wy, wz1); glEnd();
        glDepthMask(GL_TRUE); glDisable(GL_BLEND);
    }
    // markers
    R = std::max(35.0, std::min(170.0, mapSize * 0.0105)); Hh = R * 3; heads.clear();
    if (showPl) {
        auto top = tops();
        for (auto& p : l.pl) {
            if (hideCat.count(cat(p))) continue;
            bool sel = picked == p.i, del = isDel(l, p);
            unsigned c = sel ? 0xffffff : del ? 0x59648f : catColor(cat(p));
            bool person = !del && top.count(p.i); double tp = person ? top[p.i] : 0;
            double k = (sel ? 1.5 : 1) * (person ? 0.32 : 1), hy = person ? tp + 33 : Hh;
            heads[p.i] = person ? std::make_pair(hy, tp / 2) : std::make_pair(Hh, Hh / 2);
            glPushMatrix(); glTranslated(p.x, p.y + hy, p.z); glScaled(R * k, R * k, R * k); drawShape(sphere, c); glPopMatrix();
            glPushMatrix();
            if (person) { glTranslated(p.x, p.y + (hy + tp) / 2, p.z); glScaled(R * 0.25, hy - tp, R * 0.25); } else { glTranslated(p.x, p.y + Hh / 2, p.z); glScaled(R, Hh, R); }
            drawShape(stem, c); glPopMatrix();
            double a = p.ry * M_PI / 180, dx = std::sin(a), dz = std::cos(a);
            glPushMatrix(); glTranslated(p.x + dx * R * k * 1.7, p.y + hy, p.z + dz * R * k * 1.7); glRotated(p.ry, 0, 1, 0); glRotated(90, 1, 0, 0); glScaled(R * k, R * k, R * k); drawShape(cone, c); glPopMatrix();
            if (changed(p)) {
                glColor3f(1, 1, 1); glBegin(GL_LINES); glVertex3d(p.ox, p.oy + Hh, p.oz); glVertex3d(p.x, p.y + Hh, p.z); glEnd();
                glPushMatrix(); glTranslated(p.ox, p.oy + Hh, p.oz); glScaled(R * 0.5, R * 0.5, R * 0.5); drawShape(sphere, 0x8890b0); glPopMatrix();
            }
        }
    }
    if (showBx && !l.L->boxes.empty()) {
        glColor3f(0x46 / 255.f, 0xc2 / 255.f, 1); glBegin(GL_LINES);
        for (auto& b : l.L->boxes) { double x1 = b[0], yy = b[1], z1 = b[2], x2 = b[3], z2 = b[4];
            glVertex3d(x1, yy, z1); glVertex3d(x2, yy, z1); glVertex3d(x2, yy, z1); glVertex3d(x2, yy, z2); glVertex3d(x2, yy, z2); glVertex3d(x1, yy, z2); glVertex3d(x1, yy, z2); glVertex3d(x1, yy, z1); }
        glEnd();
    }
    glDisable(GL_FOG); glDisable(GL_DEPTH_TEST); glDisable(GL_SCISSOR_TEST);
    glMatrixMode(GL_PROJECTION); glPopMatrix(); glMatrixMode(GL_MODELVIEW); glPopMatrix();
    glColor4f(1, 1, 1, 1);
}

// ---------- mouse and keys ----------
static struct { int mode = 0; double x = 0, y = 0, yaw = 0, pitch = 0; bool grab = false; V3 g; int drag = -1; bool dragMoved = false; double downX = 0, downY = 0, downT = 0; bool down = false; } G;
static double helpUntil = -1;
void input3d(float mx, float my, bool hovered) {
    ImGuiIO& io = ImGui::GetIO();
    if (cur < 0 || mapLoaded < 0) return;
    EdLevel& l = D[cur];
    bool shift = io.KeyShift || io.KeyCtrl;
    // presses start on the view
    for (int b = 0; b < 3; b++) if (io.MouseClicked[b] && hovered && !G.down) {
        G.down = true; G.downX = mx; G.downY = my; G.downT = now(); stopAnim();
        if (helpUntil < 0) helpUntil = now() + 4000;
        if (b == 0 && io.MouseClickedCount[0] == 2) { zoomAt(mx, my, 0.5, true); G.mode = 0; continue; }
        if (b == 0 && editing && showPl) { int p = pick3d(mx, my); if (p >= 0) { G.drag = p; G.dragMoved = false; picked = p; G.mode = 3; continue; } }
        bool orbit = b != 0 || shift;
        G.mode = orbit ? 2 : 1; G.x = mx; G.y = my; G.yaw = K.yaw; G.pitch = K.pitch; G.grab = !orbit && ground(mx, my, G.g);
    }
    if (G.down) {
        bool any = io.MouseDown[0] || io.MouseDown[1] || io.MouseDown[2];
        if (G.mode == 3 && G.drag >= 0 && G.drag < (int)l.pl.size()) {
            EPl& p = l.pl[G.drag]; V3 w;
            if (hitPlane(mx, my, p.y, w) && (std::fabs(mx - G.downX) > 1 || std::fabs(my - G.downY) > 1)) { G.dragMoved = true; p.x = clamp16(w.x); p.z = clamp16(w.z); if (p.added >= 0) { auto& a = l.adds[p.added]; a.x = p.x; a.z = p.z; } }
        } else if (G.mode == 1) {
            V3 w; if (G.grab && ground(mx, my, w)) { K.target.x += G.g.x - w.x; K.target.y += G.g.y - w.y; K.target.z += G.g.z - w.z; update(); }
            else { double k = K.dist / std::max(1, K.h), dx = mx - G.x, dy = my - G.y; G.x = mx; G.y = my;
                K.target.x -= (dx * std::cos(K.yaw) + dy * std::sin(K.yaw)) * k; K.target.z -= (-dx * std::sin(K.yaw) + dy * std::cos(K.yaw)) * k; update(); }
        } else if (G.mode == 2) { K.yaw = G.yaw - (mx - G.x) * 0.006; K.pitch = G.pitch - (my - G.y) * 0.005; update(); }
        if (!any) {
            if (G.mode == 3) { if (G.dragMoved) saveEdits(); }
            else if (std::hypot(mx - G.downX, my - G.downY) < 10 && now() - G.downT < 700 && showPl) picked = pick3d(mx, my);
            G.down = false; G.mode = 0; G.drag = -1;
        }
    }
    if (hovered && io.MouseWheel != 0) { double dy = -io.MouseWheel * 100; zoomAt(mx, my, std::pow(1.0018, std::max(-400.0, std::min(400.0, dy * (io.KeyCtrl ? 2.5 : 1)))), false); if (helpUntil < 0) helpUntil = now() + 4000; }
    if (hovered) ImGui::SetMouseCursor(G.mode == 1 ? ImGuiMouseCursor_ResizeAll : G.mode == 3 ? ImGuiMouseCursor_Hand : ImGuiMouseCursor_Arrow);
    // keys, when no text field has the keyboard
    if (!io.WantTextInput && ovl == Ovl::None && !io.KeyAlt) {
        auto P = [](ImGuiKey k) { return ImGui::IsKeyPressed(k, true); };
        bool used = true;
        if (P(ImGuiKey_W) || P(ImGuiKey_UpArrow)) nudge(0, -1); else if (P(ImGuiKey_S) || P(ImGuiKey_DownArrow)) nudge(0, 1);
        else if (P(ImGuiKey_A) || P(ImGuiKey_LeftArrow)) nudge(-1, 0); else if (P(ImGuiKey_D) || P(ImGuiKey_RightArrow)) nudge(1, 0);
        else if (P(ImGuiKey_Q)) { K.yaw += 0.08; update(); } else if (P(ImGuiKey_E)) { K.yaw -= 0.08; update(); }
        else if (P(ImGuiKey_R)) { K.pitch += 0.06; update(); } else if (P(ImGuiKey_F)) { K.pitch -= 0.06; update(); }
        else if (P(ImGuiKey_Equal) || P(ImGuiKey_KeypadAdd)) zoomC(0.75); else if (P(ImGuiKey_Minus) || P(ImGuiKey_KeypadSubtract)) zoomC(1 / 0.75);
        else if (P(ImGuiKey_Home)) fit3d();
        else used = false;
        if (used && helpUntil < 0) helpUntil = now() + 4000;
    }
}
// on-screen buttons at the top right, the compass needle, and a short help line
void pad3d() {
    ImDrawList* dl = ImGui::GetWindowDrawList(); ImVec2 wp = ImGui::GetWindowPos(), ws = ImGui::GetWindowSize();
    if (mapLoaded < 0) { const char* m = "Loading the map..."; ImVec2 t = ImGui::CalcTextSize(m); dl->AddText(ImVec2(wp.x + (ws.x - t.x) / 2, wp.y + ws.y * 0.4f), IM_COL32(223, 229, 255, 255), m); return; }
    float b = S(44), g = S(5), x0 = wp.x + ws.x - S(8) - 4 * b - 3 * g, y0 = wp.y + S(8);
    const char* labels[8] = {"+", "-", "<", ">", "^", "v", "Top", "N"};
    const char* tips[8] = {"Zoom in", "Zoom out", "Turn left", "Turn right", "Tilt toward the horizon", "Tilt toward top-down", "Switch between top-down and tilted", "Face north"};
    ImGui::PushStyleColor(ImGuiCol_Button, ImVec4(0x15 / 255.f, 0x1d / 255.f, 0x4d / 255.f, 0.85f)); ImGui::PushStyleColor(ImGuiCol_Border, ImVec4(0x3a / 255.f, 0x46 / 255.f, 0x85 / 255.f, 1));
    for (int i = 0; i < 8; i++) {
        ImGui::SetCursorScreenPos(ImVec2(x0 + (i % 4) * (b + g), y0 + (i / 4) * (b + g)));
        ImGui::PushID(i); ImGui::PushFont(i >= 6 ? F.small : F.bold);
        bool hit = ImGui::Button(i < 6 ? "##p" : labels[i], ImVec2(b, b));
        ImGui::PopFont(); ImGui::PopID();
        if (ImGui::IsItemHovered()) ImGui::SetTooltip("%s", tips[i]);
        ImVec2 c(x0 + (i % 4) * (b + g) + b / 2, y0 + (i / 4) * (b + g) + b / 2); ImU32 w = IM_COL32(232, 236, 255, 255); float k = b * 0.2f;
        if (i == 0) { dl->AddLine(ImVec2(c.x - k, c.y), ImVec2(c.x + k, c.y), w, 2.5f); dl->AddLine(ImVec2(c.x, c.y - k), ImVec2(c.x, c.y + k), w, 2.5f); }
        if (i == 1) dl->AddLine(ImVec2(c.x - k, c.y), ImVec2(c.x + k, c.y), w, 2.5f);
        if (i == 2 || i == 3) { float s = i == 2 ? -1.f : 1.f; dl->PathArcTo(c, k, (float)M_PI * 0.2f, (float)M_PI * 1.8f, 16); dl->PathStroke(w, 0, 2.2f);
            ImVec2 tip(c.x + k * std::cos((float)M_PI * (s < 0 ? 0.2f : 1.8f)), c.y + k * std::sin((float)M_PI * (s < 0 ? 0.2f : 1.8f)));
            dl->AddTriangleFilled(ImVec2(tip.x - 4 * uiScale, tip.y - 4 * uiScale * s), ImVec2(tip.x + 4 * uiScale, tip.y - 4 * uiScale * s), ImVec2(tip.x, tip.y + 3 * uiScale * s), w); }
        if (i == 4 || i == 5) { float s = i == 4 ? -1.f : 1.f; dl->AddLine(ImVec2(c.x - k, c.y + s * k), ImVec2(c.x + k, c.y + s * k), w, 2.2f); dl->AddTriangleFilled(ImVec2(c.x, c.y + s * k * 0.5f - s * k * 1.2f), ImVec2(c.x - k * 0.6f, c.y + s * k * 0.4f), ImVec2(c.x + k * 0.6f, c.y + s * k * 0.4f), w); }
        if (i == 7) {   // needle: turns with the view
            double a = K.yaw; ImVec2 nc(c.x - b * 0.18f, c.y); float r = b * 0.17f;
            ImVec2 tip(nc.x + (float)std::sin(a) * -r, nc.y - (float)std::cos(a) * r);
            ImVec2 l1(nc.x + (float)std::cos(a) * r * 0.45f, nc.y + (float)std::sin(a) * r * 0.45f), l2(nc.x - (float)std::cos(a) * r * 0.45f, nc.y - (float)std::sin(a) * r * 0.45f);
            dl->AddTriangleFilled(tip, l1, l2, IM_COL32(255, 107, 107, 255));
        }
        if (hit) { if (i == 0) zoomC(0.6); else if (i == 1) zoomC(1 / 0.6); else if (i == 2) turn(M_PI / 6); else if (i == 3) turn(-M_PI / 6); else if (i == 4) tilt(0.25); else if (i == 5) tilt(-0.25); else if (i == 6) topDown(); else north(); }
    }
    ImGui::PopStyleColor(2);
    double t = now();
    if (helpUntil < 0 || t < helpUntil + 600) {
        float alpha = helpUntil < 0 ? 1.f : (float)std::max(0.0, std::min(1.0, (helpUntil + 600 - t) / 600));
        const char* help = "Drag to move  ·  right-drag (or Shift+drag) to turn and tilt  ·  scroll to zoom  ·  double-click to zoom in  ·  keys: WASD move, Q/E turn, R/F tilt, +/- zoom, Home fits";
        float maxw = std::min(S(420), ws.x - 4 * b - S(40));
        ImGui::PushFont(F.small); ImVec2 ts = ImGui::CalcTextSize(help, nullptr, false, maxw);
        ImVec2 p(wp.x + S(8), wp.y + (editing ? S(42) : S(8)));
        dl->AddRectFilled(p, ImVec2(p.x + ts.x + S(20), p.y + ts.y + S(16)), IM_COL32(11, 17, 48, (int)(204 * alpha)), S(10));
        dl->AddText(F.small, F.small->FontSize, ImVec2(p.x + S(10), p.y + S(8)), IM_COL32(223, 229, 255, (int)(255 * alpha)), help, nullptr, maxw);
        ImGui::PopFont();
    }
}

}  // namespace app
