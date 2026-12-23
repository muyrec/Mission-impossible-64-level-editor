// Maps and models: walks the game's display lists into textured triangles, and draws the 2D overview.
#include "core.h"
#include <algorithm>
#include <cmath>
#include <deque>

namespace mi64 {

#include "pose.inc"

static std::map<int, std::unique_ptr<Mesh>> g_mesh3;
static std::map<int, std::unique_ptr<Map2D>> g_map2;
static std::map<std::string, std::unique_ptr<Mesh>> g_models;
static std::set<int> g_mesh3done, g_map2done;
static std::set<std::string> g_modelDone;
static void clearEdited();
void clearGfxCaches() { g_mesh3.clear(); g_map2.clear(); g_models.clear(); g_mesh3done.clear(); g_map2done.clear(); g_modelDone.clear(); clearEdited(); }

bool dlOpOk(int op);
static bool okOp(int op) { return dlOpOk(op); }
bool dlOpOk(int op) {
    switch (op) {
    case 0x01: case 0x04: case 0x06: case 0xB1: case 0xB2: case 0xB3: case 0xB4: case 0xB5: case 0xB6: case 0xB7: case 0xB8: case 0xB9: case 0xBA: case 0xBB: case 0xBC: case 0xBD: case 0xBE: case 0xBF:
    case 0xE4: case 0xE5: case 0xE6: case 0xE7: case 0xE8: case 0xE9: case 0xED: case 0xEE: case 0xEF: case 0xF0: case 0xF1: case 0xF2: case 0xF3: case 0xF4: case 0xF5: case 0xF6: case 0xF7:
    case 0xF8: case 0xF9: case 0xFA: case 0xFB: case 0xFC: case 0xFD: case 0xFE: case 0xFF: case 0x00: return true;
    }
    return false;
}
static std::vector<uint32_t> dlEntries(const Bytes& b) {
    std::vector<uint32_t> out;
    for (size_t i = 3; i * 4 + 12 <= b.size(); i += 3) { uint32_t a = u32(b.data(), i * 4); if ((a >> 24) != 4) break; out.push_back(a & 0xFFFFFF); }
    return out;
}
struct Tile { int fmt = 0, siz = 2, line = 0, tmem = 0, pal = 0, cmt = 0, maskt = 0, cms = 0, masks = 0; double uls = 0, ult = 0, lrs = 0, lrt = 0; };
struct TexInfo { uint32_t addr; int fmt, siz, w, h, stride; bool hasPal; std::vector<int> pal; bool palIA; int cms, cmt; double uls, ult; };
struct Vtx { int x, y, z, r, g, b, s, t; };
struct WState { std::optional<Vtx> vbuf[32]; bool hasTimg = false; uint32_t timg0 = 0; std::map<int, Tile> tiles; std::map<int, uint32_t> tmem; std::map<int, std::pair<uint32_t, int>> tlut; bool texOn = false; double sc[2] = {1, 1}; bool palIA = false; };
struct WTri { int key; double v[3][8]; };
struct Walked { std::vector<WTri> tris; std::vector<TexInfo> textures; std::unordered_map<std::string, int> keyIdx; };

static std::string fmtNum(double v) {   // the way JS writes a number in a string key
    char s[64]; if (v == (long long)v) snprintf(s, sizeof s, "%lld", (long long)v); else snprintf(s, sizeof s, "%.17g", v); return s;
}
static int currentTex(const Bytes& b, WState& st, Walked& W, int seg) {
    auto ti = st.tiles.find(0); if (ti == st.tiles.end()) return -1;
    Tile& t = ti->second;
    auto ld = st.tmem.find(t.tmem); if (ld == st.tmem.end() || (ld->second >> 24) != (uint32_t)seg) return -1;
    int w = (int)std::floor(t.lrs - t.uls) + 1, h = (int)std::floor(t.lrt - t.ult) + 1;
    if (t.masks) w = 1 << t.masks;
    if (t.maskt) h = 1 << t.maskt;
    if (!(w >= 1 && w <= 512 && h >= 1 && h <= 512)) return -1;
    static const double BPP[4] = {0.5, 1, 2, 4};
    int stride = t.line ? t.line * 8 : (int)std::floor(w * BPP[t.siz]);
    uint32_t addr = ld->second & 0xFFFFFF;
    bool hasPal = false; std::vector<int> pal;
    if (t.fmt == 2) {
        int base = t.siz == 0 ? 0x100 + t.pal * 16 : 0x100;
        auto tl = st.tlut.find(base); if (tl == st.tlut.end() && !st.tlut.empty()) tl = st.tlut.begin();
        if (tl != st.tlut.end() && (tl->second.first >> 24) == (uint32_t)seg) {
            hasPal = true; uint32_t pa = tl->second.first & 0xFFFFFF;
            for (int i = 0; i < std::min(tl->second.second, 256) && pa + 2 * i + 2 <= b.size(); i++) pal.push_back(u16(b.data(), pa + 2 * i));
        }
    }
    std::string key = std::to_string(addr) + "|" + std::to_string(t.fmt) + "|" + std::to_string(t.siz) + "|" + std::to_string(w) + "|" + std::to_string(h) + "|" + std::to_string(stride) + "|";
    for (size_t i = 0; i < pal.size(); i++) { if (i) key += ","; key += std::to_string(pal[i]); }
    key += std::string("|") + (st.palIA ? "1" : "0") + "|" + std::to_string(t.cms) + "|" + std::to_string(t.cmt);
    auto f = W.keyIdx.find(key); if (f != W.keyIdx.end()) return f->second;
    W.textures.push_back({addr, t.fmt, t.siz, w, h, stride, hasPal, pal, st.palIA, t.cms, t.cmt, t.uls, t.ult});
    return W.keyIdx[key] = (int)W.textures.size() - 1;
}
// skip: display lists [start, end] left in the file but no longer drawn (hidden scenery pieces)
static Walked walk(const Bytes& b, const std::vector<uint32_t>* startsIn, int seg, bool autoExtra, const std::vector<std::pair<uint32_t, uint32_t>>* skip = nullptr) {
    Walked W; std::set<uint32_t> seen; std::vector<uint8_t> visited(b.size() / 8 + 2, 0);
    if (skip) for (auto& r : *skip) { seen.insert(r.first); for (uint32_t pc = r.first; pc <= r.second && pc / 8 < visited.size(); pc += 8) if (pc % 8 == 0) visited[pc / 8] = 1; }
    std::deque<uint32_t> starts; { auto s = startsIn ? *startsIn : dlEntries(b); starts.assign(s.begin(), s.end()); }
    bool extraDone = false;
    while (!starts.empty()) {
        uint32_t start = starts.front(); starts.pop_front();
        if (seen.count(start)) goto extra; seen.insert(start);
        {
            WState st; std::vector<uint32_t> stack{start}; int steps = 0;
            while (!stack.empty() && steps < 200000) {
                uint32_t pc = stack.back(); stack.pop_back();
                while (pc + 8 <= b.size() && steps < 200000) {
                    steps++; if (pc % 8 == 0) visited[pc / 8] = 1;
                    uint32_t w0 = u32(b.data(), pc), w1 = u32(b.data(), pc + 4); int op = w0 >> 24; pc += 8;
                    if (!okOp(op)) break;
                    if (op == 0xB8) break;
                    if (op == 0x06) { if ((w1 >> 24) == (uint32_t)seg) { if (((w0 >> 16) & 0xFF) == 0) stack.push_back(pc); stack.push_back(w1 & 0xFFFFFF); break; } continue; }
                    if (op == 0x04) {
                        int cnt = (w0 >> 10) & 0x3F, v0 = ((w0 >> 16) & 0xFF) >> 1; uint32_t off = w1 & 0xFFFFFF;
                        if ((w1 >> 24) != (uint32_t)seg || !(cnt >= 1 && cnt <= 32 && v0 + cnt <= 32) || off + cnt * 16 > b.size()) continue;
                        for (int k = 0; k < cnt; k++) { size_t p = off + 16 * k; st.vbuf[v0 + k] = Vtx{s16(b.data(), p), s16(b.data(), p + 2), s16(b.data(), p + 4), b[p + 12], b[p + 13], b[p + 14], s16(b.data(), p + 8), s16(b.data(), p + 10)}; }
                        continue;
                    }
                    if (op == 0xBF || op == 0xB1) {
                        int idx[2][3] = {{(int)((w1 >> 16) & 0xFF), (int)((w1 >> 8) & 0xFF), (int)(w1 & 0xFF)}, {0, 0, 0}}; int nt = 1;
                        if (op == 0xB1) { idx[0][0] = (w0 >> 16) & 0xFF; idx[0][1] = (w0 >> 8) & 0xFF; idx[0][2] = w0 & 0xFF; idx[1][0] = (w1 >> 16) & 0xFF; idx[1][1] = (w1 >> 8) & 0xFF; idx[1][2] = w1 & 0xFF; nt = 2; }
                        int key = st.texOn ? currentTex(b, st, W, seg) : -1;
                        for (int q = 0; q < nt; q++) {
                            const Vtx* vs[3]; bool ok = true;
                            for (int j = 0; j < 3; j++) { int i = idx[q][j] >> 1; if (i >= 32 || !st.vbuf[i]) { ok = false; break; } vs[j] = &*st.vbuf[i]; }
                            if (!ok) continue;
                            WTri T; T.key = key;
                            for (int j = 0; j < 3; j++) {
                                const Vtx& v = *vs[j];
                                T.v[j][0] = v.x; T.v[j][1] = v.y; T.v[j][2] = v.z; T.v[j][3] = v.r; T.v[j][4] = v.g; T.v[j][5] = v.b;
                                if (key >= 0) { const TexInfo& info = W.textures[key]; T.v[j][6] = v.s * st.sc[0] / 32 - info.uls; T.v[j][7] = v.t * st.sc[1] / 32 - info.ult; }
                                else { T.v[j][6] = 0; T.v[j][7] = 0; }
                            }
                            W.tris.push_back(T);
                        }
                        continue;
                    }
                    if (op == 0xBB) { st.texOn = (w0 & 0xFF) != 0; uint32_t a = w1 >> 16, c = w1 & 0xFFFF; st.sc[0] = (a ? a : 0x10000) / 65536.0; st.sc[1] = (c ? c : 0x10000) / 65536.0; continue; }
                    if (op == 0xBA) { int sft = (w0 >> 8) & 0xFF, ln = w0 & 0xFF; if (sft <= 14 && 14 < sft + ln) st.palIA = ((w1 >> 14) & 3) == 3; continue; }
                    if (op == 0xFD) { st.hasTimg = true; st.timg0 = w1; continue; }
                    if (op == 0xF5) {
                        Tile t; t.fmt = (w0 >> 21) & 7; t.siz = (w0 >> 19) & 3; t.line = (w0 >> 9) & 0x1FF; t.tmem = w0 & 0x1FF; t.pal = (w1 >> 20) & 15;
                        t.cmt = (w1 >> 18) & 3; t.maskt = (w1 >> 14) & 15; t.cms = (w1 >> 8) & 3; t.masks = (w1 >> 4) & 15;
                        st.tiles[(w1 >> 24) & 7] = t; continue;
                    }
                    if (op == 0xF3 || op == 0xF4) { auto t = st.tiles.find((w1 >> 24) & 7); if (t != st.tiles.end() && st.hasTimg) st.tmem[t->second.tmem] = st.timg0; continue; }
                    if (op == 0xF0) { auto t = st.tiles.find((w1 >> 24) & 7); if (t != st.tiles.end() && st.hasTimg) st.tlut[t->second.tmem] = {st.timg0, (int)((w1 >> 14) & 0x3FF) + 1}; continue; }
                    if (op == 0xF2) {
                        int tile = (w1 >> 24) & 7; Tile& t = st.tiles[tile];
                        t.uls = ((w0 >> 12) & 0xFFF) / 4.0; t.ult = (w0 & 0xFFF) / 4.0; t.lrs = ((w1 >> 12) & 0xFFF) / 4.0; t.lrt = (w1 & 0xFFF) / 4.0;
                        continue;
                    }
                }
            }
        }
    extra:
        if (starts.empty() && !extraDone && autoExtra) {
            // display lists the table doesn't list: walk blocks whose vertex loads were never reached
            extraDone = true;
            for (size_t i = 0; i + 8 < b.size(); i += 8) {
                if (visited[i / 8]) continue;
                uint32_t w0 = u32(b.data(), i), w1 = u32(b.data(), i + 4);
                if ((w0 >> 24) != 0x04 || (w1 >> 24) != (uint32_t)seg) continue;
                int cnt = (w0 >> 10) & 0x3F; if (!(cnt >= 1 && cnt <= 32) || (int)(w0 & 0x3FF) != cnt * 16 - 1) continue;
                size_t j = i;
                while (j >= 8) { int p0 = b[j - 8]; if (!okOp(p0) || p0 == 0xB8 || p0 == 0x00 || visited[(j - 8) / 8]) break; j -= 8; }
                if (!seen.count((uint32_t)j)) starts.push_back((uint32_t)j);
            }
        }
    }
    return W;
}
static void rgba16(int v, uint8_t* o) { o[0] = ((v >> 11) & 31) * 255 / 31; o[1] = ((v >> 6) & 31) * 255 / 31; o[2] = ((v >> 1) & 31) * 255 / 31; o[3] = v & 1 ? 255 : 0; }
static void ia16(int v, uint8_t* o) { o[0] = o[1] = o[2] = v >> 8; o[3] = v & 255; }
static Bytes decodeTex(const Bytes& b, const TexInfo& t) {
    Bytes o((size_t)t.w * t.h * 4, 0);
    auto cv = [&](int c, uint8_t* p) { if (t.palIA) ia16(c, p); else rgba16(c, p); };
    for (int y = 0; y < t.h; y++) {
        size_t row = t.addr + (size_t)y * t.stride;
        for (int x = 0; x < t.w; x++) {
            uint8_t* p = &o[((size_t)y * t.w + x) * 4];
            if (t.siz == 0) {
                int byte = row + (x >> 1) < b.size() ? b[row + (x >> 1)] : 0, n = x % 2 == 0 ? byte >> 4 : byte & 15;
                if (t.fmt == 2) cv(t.hasPal && n < (int)t.pal.size() ? t.pal[n] : 0, p);
                else if (t.fmt == 3) { int v = (n >> 1) * 255 / 7; p[0] = p[1] = p[2] = v; p[3] = n & 1 ? 255 : 0; }
                else p[0] = p[1] = p[2] = p[3] = n * 17;
            } else if (t.siz == 1) {
                int n = row + x < b.size() ? b[row + x] : 0;
                if (t.fmt == 2) cv(t.hasPal && n < (int)t.pal.size() ? t.pal[n] : 0, p);
                else if (t.fmt == 3) { p[0] = p[1] = p[2] = (n >> 4) * 17; p[3] = (n & 15) * 17; }
                else p[0] = p[1] = p[2] = p[3] = n;
            } else if (t.siz == 2) {
                size_t q = row + 2 * x; int v = q + 2 <= b.size() ? u16(b.data(), q) : 0;
                if (t.fmt == 3) ia16(v, p); else rgba16(v, p);
            } else {
                size_t q = row + 4 * x; if (q + 4 <= b.size()) { p[0] = b[q]; p[1] = b[q + 1]; p[2] = b[q + 2]; p[3] = b[q + 3]; }
            }
        }
    }
    return o;
}
static std::unique_ptr<Mesh> pack(const Bytes& b, const Walked& W, double scale) {
    auto M = std::make_unique<Mesh>();
    for (auto& t : W.textures) {
        Texture T; T.w = t.w; T.h = t.h; T.cms = t.cms; T.cmt = t.cmt; T.rgba = decodeTex(b, t);
        for (size_t i = 3; i < T.rgba.size(); i += 4) if (T.rgba[i] < 250) { T.alpha = true; break; }
        M->textures.push_back(std::move(T));
    }
    std::map<int, std::vector<const WTri*>> groups;
    for (auto& tr : W.tris) groups[tr.key].push_back(&tr);
    double x0 = 1e9, y0 = 1e9, z0 = 1e9, x1 = -1e9, y1 = -1e9, z1 = -1e9;
    for (auto& kv : groups) {
        Group G; G.tex = kv.first; G.n = (int)kv.second.size();
        G.pos.reserve(G.n * 9); G.col.reserve(G.n * 9); if (G.tex >= 0) G.uv.reserve(G.n * 6);
        double tw = G.tex >= 0 ? M->textures[G.tex].w : 1, th = G.tex >= 0 ? M->textures[G.tex].h : 1;
        for (const WTri* tr : kv.second) for (int j = 0; j < 3; j++) {
            const double* v = tr->v[j];
            double X = v[0] * scale, Y = v[1] * scale, Z = v[2] * scale;
            G.pos.push_back((float)X); G.pos.push_back((float)Y); G.pos.push_back((float)Z);
            G.col.push_back((uint8_t)v[3]); G.col.push_back((uint8_t)v[4]); G.col.push_back((uint8_t)v[5]);
            if (G.tex >= 0) { G.uv.push_back((float)(v[6] / tw)); G.uv.push_back((float)(v[7] / th)); }
            if (X < x0) x0 = X; if (X > x1) x1 = X; if (Y < y0) y0 = Y; if (Y > y1) y1 = Y; if (Z < z0) z0 = Z; if (Z > z1) z1 = Z;
        }
        M->groups.push_back(std::move(G));
    }
    M->tris = (int)W.tris.size();
    double bb[6] = {x0, y0, z0, x1, y1, z1}; memcpy(M->bbox, bb, sizeof bb);
    return M;
}
const Mesh* mesh3d(int m) {
    if (g_mesh3done.count(m)) { auto f = g_mesh3.find(m); return f == g_mesh3.end() ? nullptr : f->second.get(); }
    g_mesh3done.insert(m);
    const Bytes* b = file(ARC_MAPS, m); if (!b) return nullptr;
    auto r = pack(*b, walk(*b, nullptr, 4, true), 1);
    const Mesh* p = r.get(); g_mesh3[m] = std::move(r); return p;
}
std::vector<Tri3> walkTris(const Bytes& b, uint32_t start, int seg) {
    std::vector<uint32_t> s{start}; Walked W = walk(b, &s, seg, false); std::vector<Tri3> out;
    for (auto& t : W.tris) { Tri3 q; for (int j = 0; j < 3; j++) q[j] = {t.v[j][0], t.v[j][1], t.v[j][2]}; out.push_back(q); }
    return out;
}
// the map with the player's scenery edits: one edited copy per map is kept
static std::map<int, std::pair<std::string, std::unique_ptr<Mesh>>> g_mesh3e;
const Mesh* mesh3d(int m, const SceneryEdits* E) {
    if (!E || E->geoEmpty()) return mesh3d(m);
    std::string key = E->geoKey(); auto f = g_mesh3e.find(m);
    if (f != g_mesh3e.end() && f->second.first == key) return f->second.second.get();
    EditedMap em = editedMap(m, *E); if (em.b.empty()) return nullptr;
    auto r = pack(em.b, walk(em.b, nullptr, 4, true, &em.hidden), 1);
    const Mesh* p = r.get(); g_mesh3e[m] = {key, std::move(r)}; return p;
}

// ---------- 2D overview ----------
static void fillTri(std::vector<uint32_t>& img, int W, int H, const double* xs, const double* ys, uint32_t col, double grow) {
    // centre of the triangle, then push each vertex out by `grow` pixels so neighbouring triangles leave no gaps
    double cx = (xs[0] + xs[1] + xs[2]) / 3, cy = (ys[0] + ys[1] + ys[2]) / 3, X[3], Y[3];
    for (int i = 0; i < 3; i++) { double dx = xs[i] - cx, dy = ys[i] - cy, d = std::sqrt(dx * dx + dy * dy); double k = d > 1e-6 ? (d + grow) / d : 1; X[i] = cx + dx * k; Y[i] = cy + dy * k; }
    double area = (X[1] - X[0]) * (Y[2] - Y[0]) - (X[2] - X[0]) * (Y[1] - Y[0]);
    if (std::fabs(area) < 1e-9) {   // degenerate: draw it as a thin line
        for (int e = 0; e < 3; e++) { double ax = X[e], ay = Y[e], bx = X[(e + 1) % 3], by = Y[(e + 1) % 3]; int n = (int)std::max(std::fabs(bx - ax), std::fabs(by - ay)) + 1;
            for (int s = 0; s <= n; s++) { int px = (int)(ax + (bx - ax) * s / n), py = (int)(ay + (by - ay) * s / n); if (px >= 0 && py >= 0 && px < W && py < H) img[(size_t)py * W + px] = col; } }
        return;
    }
    int minx = std::max(0, (int)std::floor(std::min({X[0], X[1], X[2]}))), maxx = std::min(W - 1, (int)std::ceil(std::max({X[0], X[1], X[2]})));
    int miny = std::max(0, (int)std::floor(std::min({Y[0], Y[1], Y[2]}))), maxy = std::min(H - 1, (int)std::ceil(std::max({Y[0], Y[1], Y[2]})));
    double sgn = area > 0 ? 1 : -1;
    for (int y = miny; y <= maxy; y++) {
        double py = y + 0.5;
        for (int x = minx; x <= maxx; x++) {
            double px = x + 0.5; bool in = true;
            for (int e = 0; e < 3 && in; e++) { int f = (e + 1) % 3; double c = ((X[f] - X[e]) * (py - Y[e]) - (Y[f] - Y[e]) * (px - X[e])) * sgn; if (c < 0) in = false; }
            if (in) img[(size_t)y * W + x] = col;
        }
    }
}
static std::unique_ptr<Map2D> draw2d(const Walked& Wk, const Map2D* frame);
const Map2D* map2d(int m) {
    if (g_map2done.count(m)) { auto f = g_map2.find(m); return f == g_map2.end() ? nullptr : f->second.get(); }
    g_map2done.insert(m);
    const Bytes* b = file(ARC_MAPS, m); if (!b) return nullptr;
    Walked Wk = walk(*b, nullptr, 4, true);
    if (Wk.tris.size() < 20) return nullptr;
    auto R = draw2d(Wk, nullptr);
    const Map2D* p = R.get(); g_map2[m] = std::move(R); return p;
}
static std::map<int, std::pair<std::string, std::unique_ptr<Map2D>>> g_map2e;
const Map2D* map2d(int m, const SceneryEdits* E) {
    if (!E || E->geoEmpty()) return map2d(m);
    const Map2D* base = map2d(m); if (!base) return nullptr;
    std::string key = E->geoKey(); auto f = g_map2e.find(m);
    if (f != g_map2e.end() && f->second.first == key) return f->second.second.get();
    EditedMap em = editedMap(m, *E); if (em.b.empty()) return base;
    Walked Wk = walk(em.b, nullptr, 4, true, &em.hidden);
    auto R = draw2d(Wk, base);   // an edited map keeps the original framing
    const Map2D* p = R.get(); g_map2e[m] = {key, std::move(R)}; return p;
}
static std::unique_ptr<Map2D> draw2d(const Walked& Wk, const Map2D* frame) {
    double x0 = 1e9, x1 = -1e9, z0 = 1e9, z1 = -1e9, lo = 1e9, hi = -1e9;
    for (auto& t : Wk.tris) for (int j = 0; j < 3; j++) { x0 = std::min(x0, t.v[j][0]); x1 = std::max(x1, t.v[j][0]); z0 = std::min(z0, t.v[j][2]); z1 = std::max(z1, t.v[j][2]); lo = std::min(lo, t.v[j][1]); hi = std::max(hi, t.v[j][1]); }
    int W = 1400; double S = W / std::max(1.0, x1 - x0); int H = std::max(1, (int)std::floor((z1 - z0) * S));
    if (H > 2000) { S = 2000 / (z1 - z0); W = (int)std::floor((x1 - x0) * S); H = 2000; }
    if (frame) { x0 = frame->x0; x1 = frame->x1; z0 = frame->z0; z1 = frame->z1; W = frame->w; H = frame->h; S = W / std::max(1.0, x1 - x0); lo = frame->lo; hi = frame->hi; }
    auto R = std::make_unique<Map2D>(); R->w = W; R->h = H; R->x0 = x0; R->x1 = x1; R->z0 = z0; R->z1 = z1; R->lo = lo; R->hi = hi; R->tris = (int)Wk.tris.size();
    // drawn at twice the size and scaled down, so edges come out smooth
    const int K = 2; int W2 = W * K, H2 = H * K; std::vector<uint32_t> img((size_t)W2 * H2, 0);
    std::vector<const WTri*> sorted; for (auto& t : Wk.tris) sorted.push_back(&t);
    std::stable_sort(sorted.begin(), sorted.end(), [](const WTri* a, const WTri* c) { return (a->v[0][1] + a->v[1][1] + a->v[2][1]) < (c->v[0][1] + c->v[1][1] + c->v[2][1]); });
    for (const WTri* t : sorted) {
        double kk = ((t->v[0][1] + t->v[1][1] + t->v[2][1]) / 3 - lo) / (hi - lo + 1e-9);
        uint32_t r = (uint32_t)(64 + 150 * kk), g = (uint32_t)(84 + 140 * kk), bl = (uint32_t)(112 + 130 * kk);
        uint32_t col = 0xFF000000u | bl << 16 | g << 8 | r;
        double xs[3], ys[3]; for (int j = 0; j < 3; j++) { xs[j] = (t->v[j][0] - x0) * S * K; ys[j] = (t->v[j][2] - z0) * S * K; }
        fillTri(img, W2, H2, xs, ys, col, 0.3 * K);
    }
    R->rgba.resize((size_t)W * H * 4);
    for (int y = 0; y < H; y++) for (int x = 0; x < W; x++) {
        int acc[4] = {0, 0, 0, 0};
        for (int dy = 0; dy < K; dy++) for (int dx = 0; dx < K; dx++) {
            uint32_t c = img[(size_t)(y * K + dy) * W2 + x * K + dx]; int a = c >> 24;
            acc[0] += (c & 255) * a; acc[1] += ((c >> 8) & 255) * a; acc[2] += ((c >> 16) & 255) * a; acc[3] += a;
        }
        uint8_t* o = &R->rgba[((size_t)y * W + x) * 4];
        if (acc[3]) { o[0] = acc[0] / acc[3]; o[1] = acc[1] / acc[3]; o[2] = acc[2] / acc[3]; }
        o[3] = acc[3] / (K * K);
    }
    return R;
}

// ---------- models ----------
static Bytes posedCopy(const Bytes& b) {
    // Replace each vertex load's positions with the standard pose (x20 to keep precision in int16).
    Bytes out = b; std::vector<uint32_t> stack; std::set<uint32_t> seen;
    const double* cur = nullptr; uint32_t pc = b.size() >= 8 ? u32(b.data(), 4) & 0xFFFFFF : 0;
    auto put = [&](size_t p, double v) { int x = (int)std::max(-32768.0, std::min(32767.0, jsRound(v * 20))); out[p] = (x >> 8) & 255; out[p + 1] = x & 255; };
    while (pc + 8 <= b.size() && !seen.count(pc)) {
        seen.insert(pc);
        uint32_t w0 = u32(b.data(), pc), w1 = u32(b.data(), pc + 4); int op = w0 >> 24; pc += 8;
        if (op == 0xB8) { if (!stack.empty()) { pc = stack.back(); stack.pop_back(); continue; } break; }
        if (op == 0x06 && (w1 >> 24) == 1) { if (((w0 >> 16) & 0xFF) == 0) stack.push_back(pc); pc = w1 & 0xFFFFFF; continue; }
        if (op == 0x01 && (w1 >> 24) == 0x0A) { uint32_t k = (w1 & 0xFFFFFF) >> 6; cur = k < 22 ? POSE[k] : nullptr; continue; }
        if (op == 0xBD) { cur = nullptr; continue; }
        if (op == 0x04 && (w1 >> 24) == 1 && cur) {
            int cnt = (w0 >> 10) & 0x3F; uint32_t off = w1 & 0xFFFFFF; const double* m = cur;
            for (int i = 0; i < cnt; i++) {
                size_t p = off + 16 * i; if (p + 6 > b.size()) break;
                double x = s16(b.data(), p), y = s16(b.data(), p + 2), z = s16(b.data(), p + 4);
                put(p, x * m[0] + y * m[4] + z * m[8] + m[12]); put(p + 2, x * m[1] + y * m[5] + z * m[9] + m[13]); put(p + 4, x * m[2] + y * m[6] + z * m[10] + m[14]);
            }
        }
    }
    return out;
}
const Mesh* model(const std::string& key) {
    if (g_modelDone.count(key)) { auto f = g_models.find(key); return f == g_models.end() ? nullptr : f->second.get(); }
    g_modelDone.insert(key);
    size_t us = key.find('_'); if (us == std::string::npos) return nullptr;
    std::string kind = key.substr(0, us); int i = atoi(key.c_str() + us + 1);
    std::unique_ptr<Mesh> r;
    if (kind == "chr") {
        const Bytes* b = file(ARC_CHARS, i);
        if (b && b->size() >= 8) { Bytes pb = posedCopy(*b); std::vector<uint32_t> s{u32(b->data(), 4) & 0xFFFFFF}; r = pack(pb, walk(pb, &s, 1, false), 0.05); }
    } else {
        const Bytes* b = file(kind == "dof" ? ARC_MODELS : ARC_ITEMS, i);
        if (b && b->size() >= 4) { std::vector<uint32_t> s{u32(b->data(), 0) & 0xFFFFFF}; r = pack(*b, walk(*b, &s, 1, true), 1); }
    }
    if (r && !r->tris) r.reset();
    const Mesh* p = r.get(); if (r) g_models[key] = std::move(r); return p;
}

static void clearEdited() { g_mesh3e.clear(); g_map2e.clear(); }

}  // namespace mi64
