// Scenery: the map's pieces (buildings, walls, fences...), its named objects, and the level's walkable-area boxes.
// A port of the scenery part of the web editor's mi64data.js; both must write the same edits files.
//
// A map is drawn from a two-level tree of 12-byte nodes {a, b, type, split}: types 0-2 split on x/y/z with children
// a and b, type 3 is a leaf. The top tree (root at the map info, word 0 of the file) ends in cells: a 20-byte record
// {bounding box (6 x s16), sub-tree root, cell number}. Each cell's sub-tree ends in pieces whose leaf points at a
// display list. Pieces never share vertices with other pieces. The game culls cells by their box, so a cell's box
// is redrawn around its pieces after an edit.
#include "core.h"
#include <algorithm>
#include <cmath>
#include <cstdio>

namespace mi64 {

std::vector<Tri3> walkTris(const Bytes& b, uint32_t start, int seg);   // gfx.cpp
bool dlOpOk(int op);                                                    // gfx.cpp

static std::vector<uint32_t> treeLeaves(const Bytes& b, uint32_t root) {
    std::vector<uint32_t> leaves, st{root}; std::set<uint32_t> seen;
    while (!st.empty()) {
        uint32_t n = st.back(); st.pop_back();
        if (seen.count(n) || n + 12 > b.size()) continue; seen.insert(n);
        if (s16(b.data(), n + 8) == 3) { leaves.push_back(n); continue; }
        for (uint32_t c : {u32(b.data(), n), u32(b.data(), n + 4)}) if ((c >> 24) == 4) st.push_back(c & 0xFFFFFF);
    }
    std::sort(leaves.begin(), leaves.end());
    return leaves;
}
static float f32of(uint32_t v) { float f; memcpy(&f, &v, 4); return f; }
static uint32_t bitsOf(float f) { uint32_t v; memcpy(&v, &f, 4); return v; }
static int deg360(double v) { if (!std::isfinite(v)) return 0; long long r = (long long)jsRound(v); return (int)(((r % 360) + 360) % 360); }

static std::map<int, std::unique_ptr<Scenery>> g_scen;
static std::set<int> g_scenDone;
const Scenery* scenery(int m) {
    if (g_scenDone.count(m)) { auto f = g_scen.find(m); return f == g_scen.end() ? nullptr : f->second.get(); }
    g_scenDone.insert(m);
    const Bytes* bp = file(ARC_MAPS, m); if (!bp || bp->size() <= 16) return nullptr;
    const Bytes& b = *bp; const uint8_t* d = b.data();
    auto S = std::make_unique<Scenery>(); S->m = m; S->size = b.size();
    std::map<uint32_t, int> byDl;
    uint32_t info = u32(d, 0) & 0xFFFFFF;
    if (info + 4 <= b.size()) for (uint32_t cl : treeLeaves(b, u32(d, info) & 0xFFFFFF)) {
        uint32_t rec = u32(d, cl) & 0xFFFFFF; if (rec + 20 > b.size()) continue;
        S->cells.push_back({rec, {}});
        for (uint32_t lf : treeLeaves(b, u32(d, rec + 12) & 0xFFFFFF)) {
            uint32_t dl = u32(d, lf) & 0xFFFFFF; if (dl + 8 > b.size()) continue;
            Piece p; long long end = -1;
            for (uint32_t pc = dl; pc + 8 <= b.size(); pc += 8) {
                uint32_t w0 = u32(d, pc), w1 = u32(d, pc + 4); int op = w0 >> 24;
                if (op == 0xB8) { end = pc; break; }
                if (op == 0x04 && (w1 >> 24) == 4) { int cnt = (w0 >> 10) & 0x3F; uint32_t off = w1 & 0xFFFFFF; if (cnt && off + cnt * 16 <= b.size()) p.runs.push_back({off, cnt}); }
                if (op == 0xB7 && (w1 & 0x20000)) p.lit = true;
                if (!dlOpOk(op)) break;
            }
            if (end < 0 || p.runs.empty()) continue;
            double bb[6] = {1e9, 1e9, 1e9, -1e9, -1e9, -1e9};
            for (auto& r : p.runs) for (int v = 0; v < r.second; v++) for (int a = 0; a < 3; a++) { double x = s16(d, r.first + 16 * v + 2 * a); bb[a] = std::min(bb[a], x); bb[a + 3] = std::max(bb[a + 3], x); }
            p.i = (int)S->pieces.size(); p.node = lf; p.dl = dl; p.end = (uint32_t)end; p.cell = (int)S->cells.size() - 1;
            memcpy(p.bb, bb, sizeof bb); for (int a = 0; a < 3; a++) p.c[a] = (bb[a] + bb[a + 3]) / 2;
            p.tris = walkTris(b, dl, 4);
            auto f = byDl.find(dl);
            if (f != byDl.end()) { p.dup = true; S->pieces[f->second].dup = true; } else byDl[dl] = p.i;
            S->cells.back().pieces.push_back(p.i);
            S->pieces.push_back(std::move(p));
        }
    }
    uint32_t st = u32(d, 4) & 0xFFFFFF;
    for (int kk = 0; st + 44 <= b.size(); kk++, st += 44) {
        std::string nm; for (int i = 0; i < 20 && d[st + i]; i++) nm += (char)d[st + i];
        bool ok = nm.size() > 4;
        if (ok) { std::string ext = nm.substr(nm.size() - 4); ok = ext == ".DOF" || ext == ".dof"; }
        if (ok) for (size_t i = 0; i + 4 < nm.size(); i++) { char c = nm[i]; if (!(isalnum((unsigned char)c) || c == '_')) { ok = false; break; } }
        if (!ok) break;
        int32_t ryb = i32(d, st + 36);
        Named o; o.k = kk; o.off = st; o.name = nm.substr(0, nm.size() - 4); o.x = i32(d, st + 20); o.y = i32(d, st + 24); o.z = i32(d, st + 28);
        o.ry = deg360(ryb ? f32of((uint32_t)ryb) : 0);
        S->named.push_back(o);
    }
    const Scenery* r = S.get(); g_scen[m] = std::move(S); return r;
}

// sine and cosine rounded to 12 decimals, so both editors turn a piece to exactly the same numbers
static void trig(double deg, double& cs, double& sn) { double a = deg * M_PI / 180; cs = jsRound(std::cos(a) * 1e12) / 1e12; sn = jsRound(std::sin(a) * 1e12) / 1e12; }
P3 pieceXf(const Piece& p, const Xf& t, double x, double y, double z) {
    double cs, sn; trig(t.ry, cs, sn);
    double cx = p.c[0], cz = p.c[2], ox = x - cx, oz = z - cz;
    return {cx + ox * cs + oz * sn + t.dx, y + t.dy, cz - ox * sn + oz * cs + t.dz};
}
std::vector<Tri3> pieceTris(int m, int i, const Xf& t) {
    const Scenery* S = scenery(m); std::vector<Tri3> out; if (!S || i < 0 || i >= (int)S->pieces.size()) return out;
    const Piece& p = S->pieces[i];
    for (auto& tr : p.tris) { Tri3 q; for (int k = 0; k < 3; k++) q[k] = pieceXf(p, t, tr[k].x, tr[k].y, tr[k].z); out.push_back(q); }
    return out;
}
static int clampB(double v) { return (int)std::max(-128.0, std::min(127.0, jsRound(v))); }
// writes piece p's vertices from src into dst (at the same offsets, or at the offsets in to), transformed by t
static void xformVerts(const Bytes& src, Bytes& dst, const Piece& p, const Xf& t, const std::map<uint32_t, uint32_t>* to) {
    double cs, sn; trig(t.ry, cs, sn);
    for (auto& r : p.runs) {
        uint32_t base = to ? to->at(r.first) : r.first;
        for (int v = 0; v < r.second; v++) {
            uint32_t o = r.first + 16 * v, q = base + 16 * v;
            if (to) memcpy(&dst[q], &src[o], 16);
            P3 w = pieceXf(p, t, s16(src.data(), o), s16(src.data(), o + 2), s16(src.data(), o + 4));
            put16(dst.data(), q, clamp16(w.x)); put16(dst.data(), q + 2, clamp16(w.y)); put16(dst.data(), q + 4, clamp16(w.z));
            if (p.lit && t.ry) {   // lit pieces carry normals in bytes 12-14: turn them too
                double nx = (int8_t)src[o + 12], nz = (int8_t)src[o + 14];
                dst[q + 12] = (uint8_t)(clampB(nx * cs + nz * sn) & 255); dst[q + 14] = (uint8_t)(clampB(-nx * sn + nz * cs) & 255);
            }
        }
    }
}
std::string SceneryEdits::geoKey() const {
    std::string k; char b[160];
    for (auto& kv : p) { snprintf(b, sizeof b, "p%d:%g,%g,%g,%g,%d;", kv.first, kv.second.t.dx, kv.second.t.dy, kv.second.t.dz, kv.second.t.ry, kv.second.hide ? 1 : 0); k += b; }
    for (auto& c : this->c) { snprintf(b, sizeof b, "c%d:%g,%g,%g,%g;", c.i, c.t.dx, c.t.dy, c.t.dz, c.t.ry); k += b; }
    return k;
}
/** The map file with scenery edits applied. Copies and the display lists that draw them are added at the end. */
EditedMap editedMap(int m, const SceneryEdits& E) {
    EditedMap R; const Scenery* S = scenery(m); const Bytes* bp = file(ARC_MAPS, m);
    if (!bp) return R;
    const Bytes& b = *bp;
    if (!S) { R.b = b; return R; }
    const auto& P = S->pieces; auto valid = [&](int i) { return i >= 0 && i < (int)P.size(); };
    Bytes nb = b;
    uint32_t aligned = (uint32_t)((b.size() + 15) & ~(size_t)15), at = aligned;
    auto alloc = [&](uint32_t n) { uint32_t o = at; at += (n + 15) & ~15u; return o; };
    for (auto& kv : E.p) if (valid(kv.first) && kv.second.t.moved()) xformVerts(b, nb, P[kv.first], kv.second.t, nullptr);
    for (auto& kv : E.n) {
        if (kv.first < 0 || kv.first >= (int)S->named.size()) continue;
        const Named& o = S->named[kv.first]; const NamedEd& e = kv.second;
        put32(nb.data(), o.off + 20, (uint32_t)e.x); put32(nb.data(), o.off + 24, (uint32_t)e.y); put32(nb.data(), o.off + 28, (uint32_t)e.z);
        int ry = deg360(e.ry); if (ry != o.ry) put32(nb.data(), o.off + 36, bitsOf((float)ry));
    }
    // copies: each gets its own vertices and a copy of the display list pointing at them; the piece's leaf then
    // points at a short list that draws the original (unless hidden) and its copies
    std::vector<const CopyEd*> cps; for (auto& c : E.c) if (valid(c.i)) cps.push_back(&c);
    std::map<int, std::vector<const CopyEd*>> byPiece; for (auto* c : cps) byPiece[c->i].push_back(c);
    struct Extra { int kind; uint32_t o; const Piece* p; const Xf* t; std::map<uint32_t, uint32_t> to; std::vector<uint32_t> calls; };
    std::vector<Extra> extra; std::vector<std::pair<int, uint32_t>> leafTo;
    auto hidden = [&](int i) { auto f = E.p.find(i); return f != E.p.end() && f->second.hide; };
    for (auto& kv : byPiece) {
        const Piece& p = P[kv.first]; std::vector<uint32_t> calls;
        if (!hidden(kv.first)) calls.push_back(p.dl);
        for (const CopyEd* c : kv.second) {
            std::map<uint32_t, uint32_t> to; std::vector<uint32_t> order; uint32_t vbytes = 0;
            for (auto& r : p.runs) if (!to.count(r.first)) { to[r.first] = vbytes; order.push_back(r.first); vbytes += r.second * 16; }
            uint32_t vo = alloc(vbytes); for (uint32_t off : order) to[off] += vo;
            uint32_t d0 = alloc(p.end + 8 - p.dl);
            extra.push_back({0, vo, &p, &c->t, to, {}}); extra.push_back({1, d0, &p, nullptr, to, {}});
            calls.push_back(d0);
        }
        uint32_t w0 = alloc(8 * (uint32_t)calls.size() + 8);
        extra.push_back({2, w0, &p, nullptr, {}, calls});
        leafTo.push_back({kv.first, w0});
    }
    for (auto& kv : E.p) if (kv.second.hide && valid(kv.first) && !byPiece.count(kv.first)) leafTo.push_back({kv.first, P[kv.first].end});
    Bytes out = nb; if (at > aligned) out.resize(at, 0);
    for (auto& x : extra) {
        if (x.kind == 0) xformVerts(b, out, *x.p, *x.t, &x.to);
        else if (x.kind == 1) {
            const Piece& p = *x.p; memcpy(&out[x.o], &b[p.dl], p.end + 8 - p.dl);
            for (uint32_t pc = p.dl; pc < p.end; pc += 8) if (b[pc] == 0x04 && b[pc + 4] == 4) {
                uint32_t off = u32(b.data(), pc + 4) & 0xFFFFFF; auto f = x.to.find(off);
                if (f != x.to.end()) put32(out.data(), x.o + (pc - p.dl) + 4, 0x04000000u + f->second);
            }
        } else {
            uint32_t q = x.o; for (uint32_t dd : x.calls) { put32(out.data(), q, 0x06000000u); put32(out.data(), q + 4, 0x04000000u + dd); q += 8; }
            put32(out.data(), q, 0xB8000000u); put32(out.data(), q + 4, 0);
        }
    }
    for (auto& lt : leafTo) put32(out.data(), P[lt.first].node, 0x04000000u + lt.second);
    // cell boxes around the pieces as they are now (copies included)
    std::vector<int> touched;
    auto touch = [&](int c) { if (std::find(touched.begin(), touched.end(), c) == touched.end()) touched.push_back(c); };
    for (auto& kv : E.p) if (valid(kv.first) && kv.second.t.moved()) touch(P[kv.first].cell);
    for (auto* c : cps) touch(P[c->i].cell);
    for (int ci : touched) {
        const Cell& cell = S->cells[ci]; double bb[6] = {1e9, 1e9, 1e9, -1e9, -1e9, -1e9};
        auto grow = [&](const Piece& p, const Xf& t) {
            for (auto& r : p.runs) for (int v = 0; v < r.second; v++) {
                uint32_t o = r.first + 16 * v; P3 w = pieceXf(p, t, s16(b.data(), o), s16(b.data(), o + 2), s16(b.data(), o + 4));
                double q[3] = {(double)clamp16(w.x), (double)clamp16(w.y), (double)clamp16(w.z)};
                for (int a = 0; a < 3; a++) { bb[a] = std::min(bb[a], q[a]); bb[a + 3] = std::max(bb[a + 3], q[a]); }
            }
        };
        for (int i : cell.pieces) { auto f = E.p.find(i); grow(P[i], f != E.p.end() ? f->second.t : Xf()); for (auto* c : cps) if (c->i == i) grow(P[i], c->t); }
        for (int a = 0; a < 6; a++) put16(out.data(), cell.rec + 2 * a, (int)bb[a]);
    }
    for (auto& kv : E.p) if (kv.second.hide && valid(kv.first)) R.hidden.push_back({P[kv.first].dl, P[kv.first].end});
    R.b = std::move(out); return R;
}

// ---------- walkable-area boxes (pack file 4) ----------
// {x0, floor y, z0, x1, z1, ramp direction << 8, ramp slope (float)}, then an n x n table (box to box, eight compass
// bits) guards use to see from one area into another.
Bytes boxFile(const Level& lvl, const BoxEdits& BE) {
    const Bytes* f4p = file(lvl.packOff, 4); if (!f4p) return {};
    const Bytes& f4 = *f4p; uint32_t n0 = u32(f4.data(), 8), mo = u32(f4.data(), 0);
    std::vector<const BoxAdd*> adds; for (auto& a : BE.a) if (a.s >= 0 && (uint32_t)a.s < n0) adds.push_back(&a);
    uint32_t n = n0 + (uint32_t)adds.size();
    auto src = [&](uint32_t i) { return i < n0 ? i : (uint32_t)adds[i - n0]->s; };
    Bytes nb;
    if (adds.empty()) nb = f4;
    else {
        uint32_t m2 = 0x14 + 16 * n; nb.assign(m2 + (size_t)n * n, 0);
        memcpy(nb.data(), f4.data(), 0x14); put32(nb.data(), 0, m2); put32(nb.data(), 4, m2); put32(nb.data(), 8, n);
        for (uint32_t i = 0; i < n; i++) memcpy(&nb[0x14 + 16 * i], &f4[0x14 + 16 * src(i)], 16);
        for (uint32_t i = 0; i < n; i++) for (uint32_t j = 0; j < n; j++) nb[m2 + (size_t)i * n + j] = f4[mo + (size_t)src(i) * n0 + src(j)];
    }
    auto put5 = [&](uint32_t i, const BoxEd& v) {
        size_t o = 0x14 + 16 * (size_t)i; const int* r = v.r;
        int w[5] = {std::min(r[0], r[3]), r[1], std::min(r[2], r[4]), std::max(r[0], r[3]), std::max(r[2], r[4])};
        for (int a = 0; a < 5; a++) put16(nb.data(), o + 2 * a, clamp16(w[a]));
        if (v.dir >= 0) nb[o + 10] = (uint8_t)(v.dir & 3);
    };
    for (auto& kv : BE.e) if (kv.first >= 0 && (uint32_t)kv.first < n0) put5(kv.first, kv.second);
    for (size_t j = 0; j < adds.size(); j++) put5(n0 + (uint32_t)j, adds[j]->b);
    for (int i : BE.d) if (i >= 0 && (uint32_t)i < n) { size_t o = 0x14 + 16 * (size_t)i; for (int dd : {0, 4, 6, 8}) put16(nb.data(), o + dd, BOX_GONE); }
    return nb;
}
// pack file 9: for each box, a list of the wall pieces the game checks while Ethan is in it. Header {count, number of
// walls, offset of the walls}, then one offset per box (from the start of the file), then the lists and the walls.
// A copied box gets the same list as the box it came from; the table grows by one entry, so every offset moves by 4.
Bytes zoneFile(const Level& lvl, const BoxEdits& BE) {
    const Bytes* f9p = file(lvl.packOff, 9); int n0 = (int)lvl.boxes.size();
    std::vector<const BoxAdd*> adds; for (auto& a : BE.a) if (a.s >= 0 && a.s < n0) adds.push_back(&a);
    if (!f9p || adds.empty() || f9p->size() < 12) return {};
    const Bytes& f9 = *f9p; uint32_t n9 = u32(f9.data(), 0); int N = n0 + (int)adds.size(); uint32_t cnt = std::max<uint32_t>(n9, (uint32_t)N), sh = 4 * (cnt - n9);
    if (12 + 4 * (size_t)n9 > f9.size()) return {};
    Bytes nb(f9.size() + sh, 0);
    memcpy(nb.data(), f9.data(), 12); memcpy(&nb[12 + 4 * (size_t)cnt], &f9[12 + 4 * (size_t)n9], f9.size() - (12 + 4 * (size_t)n9));
    put32(nb.data(), 0, cnt); put32(nb.data(), 8, u32(f9.data(), 8) + sh);
    for (uint32_t i = 0; i < cnt; i++) {
        uint32_t from = (int)i >= n0 && (int)i < N ? (uint32_t)adds[i - n0]->s : i;
        put32(nb.data(), 12 + 4 * i, (from < n9 ? u32(f9.data(), 12 + 4 * from) : u32(f9.data(), 12)) + sh);
    }
    return nb;
}

}  // namespace mi64
