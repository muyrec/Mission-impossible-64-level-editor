// Editor state for scenery pieces, map objects and collision boxes: the same rules as the web editor's page.
#include "app.h"
#include <algorithm>
#include <cmath>

namespace app {

PM pm = PM::Obj;
bool carryOn = true;
std::map<int, SceneryEdits> SC;
Sel sel;

void select(const Sel& s) { sel = s; picked = -1; }
void clearSel() { sel = Sel(); }

std::vector<BoxNow> boxList(const EdLevel& l) {
    std::vector<BoxNow> out; int n0 = (int)l.L->boxes.size();
    auto norm = [](BoxNow& b, const int* r) { b.r[0] = std::min(r[0], r[3]); b.r[1] = r[1]; b.r[2] = std::min(r[2], r[4]); b.r[3] = std::max(r[0], r[3]); b.r[4] = std::max(r[2], r[4]); };
    for (int i = 0; i < n0; i++) {
        const auto& o = l.L->boxes[i]; BoxNow b; b.i = i; b.src = i; b.slope = o[6];
        auto e = l.bx.e.find(i);
        if (e != l.bx.e.end()) { norm(b, e->second.r); b.dir = e->second.dir >= 0 ? e->second.dir : ((int)o[5] >> 8) & 3; b.changed = true; }
        else { int r[5] = {(int)o[0], (int)o[1], (int)o[2], (int)o[3], (int)o[4]}; norm(b, r); b.dir = ((int)o[5] >> 8) & 3; }
        b.gone = std::find(l.bx.d.begin(), l.bx.d.end(), i) != l.bx.d.end();
        out.push_back(b);
    }
    for (size_t j = 0; j < l.bx.a.size(); j++) {
        const BoxAdd& a = l.bx.a[j]; const auto& s = l.L->boxes[a.s]; BoxNow b; b.i = n0 + (int)j; b.src = a.s; b.slope = s[6];
        norm(b, a.b.r); b.dir = a.b.dir >= 0 ? a.b.dir : ((int)s[5] >> 8) & 3; b.added = true; out.push_back(b);
    }
    return out;
}
void setBox(EdLevel& l, int i, const int r[5], int dir) {
    int n0 = (int)l.L->boxes.size();
    BoxEd v; for (int a = 0; a < 5; a++) v.r[a] = r[a]; v.dir = dir;
    if (i >= n0) { if (i - n0 < (int)l.bx.a.size()) l.bx.a[i - n0].b = v; return; }
    const auto& o = l.L->boxes[i]; int od = ((int)o[5] >> 8) & 3;
    if (v.r[0] == (int)o[0] && v.r[1] == (int)o[1] && v.r[2] == (int)o[2] && v.r[3] == (int)o[3] && v.r[4] == (int)o[4] && (dir < 0 || dir == od)) l.bx.e.erase(i);
    else l.bx.e[i] = v;
}
std::vector<NamedNow> namedList(const EdLevel& l) {
    std::vector<NamedNow> out; const Scenery* S = scenery(l.L->map); if (!S) return out;
    std::map<int, std::vector<int>> by;
    for (size_t j = 0; j < l.props.size(); j++) { const EProp& q = l.props[j]; if (q.p.nk && !q.p.place && !q.added) by[*q.p.nk].push_back((int)j); }
    auto sc = SC.find(l.L->map);
    for (auto& kv : by) {
        if (kv.first < 0 || kv.first >= (int)S->named.size()) continue;
        NamedNow n; n.k = kv.first; n.o = S->named[kv.first]; n.name = n.o.name; n.props = kv.second;
        n.x = n.o.x; n.y = n.o.y; n.z = n.o.z; n.ry = n.o.ry;
        if (sc != SC.end()) { auto e = sc->second.n.find(kv.first); if (e != sc->second.n.end()) { n.x = e->second.x; n.y = e->second.y; n.z = e->second.z; n.ry = e->second.ry; n.moved = true; } }
        out.push_back(n);
    }
    return out;
}
std::optional<NamedNow> namedNow(const EdLevel& l, int k) { for (auto& n : namedList(l)) if (n.k == k) return n; return std::nullopt; }
bool propPos(const EdLevel& l, const EProp& q, double& x, double& y, double& z, double& ry) {
    if (q.p.place) {
        int pi = *q.p.place; if (pi < 0 || pi >= (int)l.pl.size()) return false;
        const EPl& P = l.pl[pi]; x = P.x + q.p.dx; y = P.y + q.p.dy; z = P.z + q.p.dz; ry = P.ry; return true;
    }
    x = q.p.x; y = q.p.y; z = q.p.z; ry = q.p.ry;
    if (q.p.nk) {
        const Scenery* S = scenery(l.L->map); auto sc = SC.find(l.L->map);
        if (S && sc != SC.end() && *q.p.nk >= 0 && *q.p.nk < (int)S->named.size()) {
            auto e = sc->second.n.find(*q.p.nk);
            if (e != sc->second.n.end()) { const Named& o = S->named[*q.p.nk]; x += e->second.x - o.x; y += e->second.y - o.y; z += e->second.z - o.z; ry += e->second.ry - o.ry; }
        }
    }
    return true;
}
const Piece* selPiece(const Sel& s, Xf& t) {
    const Scenery* S = scenery(s.m); if (!S) return nullptr; t = Xf();
    SceneryEdits& E = SC[s.m];
    if (s.kind == SEL_PIECE) { if (s.i < 0 || s.i >= (int)S->pieces.size()) return nullptr; auto f = E.p.find(s.i); if (f != E.p.end()) t = f->second.t; return &S->pieces[s.i]; }
    if (s.kind == SEL_COPY) { if (s.i < 0 || s.i >= (int)E.c.size()) return nullptr; t = E.c[s.i].t; return &S->pieces[E.c[s.i].i]; }
    return nullptr;
}
std::vector<Tri3> selTris(const Sel& s) { Xf t; const Piece* p = selPiece(s, t); return p ? pieceTris(s.m, p->i, t) : std::vector<Tri3>(); }
void trisBB(const std::vector<Tri3>& tris, double bb[6]) {
    for (int a = 0; a < 3; a++) { bb[a] = 1e9; bb[a + 3] = -1e9; }
    for (auto& t : tris) for (auto& v : t) { double q[3] = {v.x, v.y, v.z}; for (int a = 0; a < 3; a++) { bb[a] = std::min(bb[a], q[a]); bb[a + 3] = std::max(bb[a + 3], q[a]); } }
}
// pieces and copies where they are now, for picking
static std::map<int, std::pair<std::string, std::vector<SceneryItem>>> g_items;
const std::vector<SceneryItem>& sceneryItems(int m) {
    static const std::vector<SceneryItem> none;
    const Scenery* S = scenery(m); if (!S) return none;
    SceneryEdits& E = SC[m]; std::string key = E.geoKey();
    auto f = g_items.find(m); if (f != g_items.end() && f->second.first == key) return f->second.second;
    std::vector<SceneryItem> items;
    for (auto& p : S->pieces) {
        SceneryItem it; it.sel = {SEL_PIECE, m, p.i}; auto e = E.p.find(p.i);
        it.hidden = e != E.p.end() && e->second.hide;
        it.tris = e != E.p.end() && e->second.t.moved() ? pieceTris(m, p.i, e->second.t) : p.tris;
        items.push_back(std::move(it));
    }
    for (size_t j = 0; j < E.c.size(); j++) { SceneryItem it; it.sel = {SEL_COPY, m, (int)j}; it.tris = pieceTris(m, E.c[j].i, E.c[j].t); items.push_back(std::move(it)); }
    for (auto& it : items) trisBB(it.tris, it.bb);
    auto& slot = g_items[m]; slot.first = key; slot.second = std::move(items); return slot.second;
}
// floors that go with a piece: boxes lying inside its footprint
std::vector<int> boxesOn(const EdLevel& l, int m, int i, const Xf& t) {
    double bb[6]; trisBB(pieceTris(m, i, t), bb); const double M = 48; std::vector<int> out;
    for (auto& b : boxList(l)) if (!b.gone && b.r[0] >= bb[0] - M && b.r[3] <= bb[3] + M && b.r[2] >= bb[2] - M && b.r[4] <= bb[5] + M && b.r[1] >= bb[1] - M && b.r[1] <= bb[4] + M) out.push_back(b.i);
    return out;
}
// a box rectangle carried from placement t0 of piece p to placement t1 (turns other than quarter turns keep the box square to the map)
BoxEd carryRect(const Piece& p, const BoxNow& b, const Xf& t0, const Xf& t1) {
    double da = t1.ry - t0.ry; int q = (int)((((long long)jsRound(da / 90) % 4) + 4) % 4); bool quarter = std::fabs(da - jsRound(da / 90) * 90) < 1e-6;
    double cx = (b.r[0] + b.r[3]) / 2.0, cz = (b.r[2] + b.r[4]) / 2.0;
    double r = -t0.ry * M_PI / 180, c = std::cos(r), s = std::sin(r), ox = cx - t0.dx - p.c[0], oz = cz - t0.dz - p.c[2];
    double lx = p.c[0] + ox * c + oz * s, lz = p.c[2] - ox * s + oz * c;
    P3 w = pieceXf(p, t1, lx, 0, lz);
    double wd = b.r[3] - b.r[0], ht = b.r[4] - b.r[2]; int dir = b.dir;
    if (quarter && q % 2) std::swap(wd, ht);
    if (quarter) for (int k = 0; k < q; k++) { static const int map[4] = {3, 2, 0, 1}; dir = map[dir & 3]; }
    double dy = t1.dy - t0.dy;
    BoxEd e; e.r[0] = (int)jsRound(w.x - wd / 2); e.r[1] = (int)jsRound(b.r[1] + dy); e.r[2] = (int)jsRound(w.z - ht / 2); e.r[3] = (int)jsRound(w.x + wd / 2); e.r[4] = (int)jsRound(w.z + ht / 2); e.dir = dir;
    return e;
}
int carryMove(EdLevel& l, const Sel& s, const Xf& t0, const Xf& t1) {
    if (!carryOn) return 0; Xf tc; const Piece* p = selPiece(s, tc); if (!p) return 0;
    auto on = boxesOn(l, s.m, p->i, t0); auto all = boxList(l);
    for (int bi : on) { BoxEd c = carryRect(*p, all[bi], t0, t1); setBox(l, bi, c.r, c.dir); }
    return (int)on.size();
}
void setPieceT(const Sel& s, const Xf& t) {
    SceneryEdits& E = SC[s.m];
    if (s.kind == SEL_PIECE) { E.p[s.i].t = t; cleanPiece(s.m, s.i); }
    else if (s.kind == SEL_COPY && s.i >= 0 && s.i < (int)E.c.size()) E.c[s.i].t = t;
}
void cleanPiece(int m, int i) { auto& E = SC[m]; auto f = E.p.find(i); if (f != E.p.end() && !f->second.hide && !f->second.t.moved()) E.p.erase(f); }
const SceneryEdits* scGeo(int m) { auto f = SC.find(m); return f == SC.end() || f->second.geoEmpty() ? nullptr : &f->second; }
void scChanged(bool geo) {
    if (geo) mapEdited3d();
    saveEdits();
}
void bxChanged() { saveEdits(); }
// Moller-Trumbore, both sides
bool rayTri(const double o[3], const double d[3], const Tri3& t, double& k) {
    double e1[3] = {t[1].x - t[0].x, t[1].y - t[0].y, t[1].z - t[0].z}, e2[3] = {t[2].x - t[0].x, t[2].y - t[0].y, t[2].z - t[0].z};
    double p[3] = {d[1] * e2[2] - d[2] * e2[1], d[2] * e2[0] - d[0] * e2[2], d[0] * e2[1] - d[1] * e2[0]}, det = e1[0] * p[0] + e1[1] * p[1] + e1[2] * p[2];
    if (std::fabs(det) < 1e-9) return false;
    double inv = 1 / det, s[3] = {o[0] - t[0].x, o[1] - t[0].y, o[2] - t[0].z}, u = (s[0] * p[0] + s[1] * p[1] + s[2] * p[2]) * inv; if (u < 0 || u > 1) return false;
    double q[3] = {s[1] * e1[2] - s[2] * e1[1], s[2] * e1[0] - s[0] * e1[2], s[0] * e1[1] - s[1] * e1[0]}, v = (d[0] * q[0] + d[1] * q[1] + d[2] * q[2]) * inv; if (v < 0 || u + v > 1) return false;
    k = (e2[0] * q[0] + e2[1] * q[1] + e2[2] * q[2]) * inv; return k > 0;
}

}  // namespace app
