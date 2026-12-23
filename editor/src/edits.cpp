// Editor state: moved, copied and deleted objects, script numbers and text, kept between runs.
#include "app.h"
#include <algorithm>
#include <cmath>
#include <fstream>
#include <sstream>

namespace app {

std::vector<EdLevel> D;
int cur = -1;
bool editing = false, mode3d = false, showPl = true, showBx = false, showModels = true;
int picked = -1;
std::set<std::string> hideCat;
std::string status;

static const std::vector<MissionGroup> MISSIONS = {
    {"Ice Hit", {{"0BE1E00", "Lundkwist Base"}, {"0BD7AC0", "Subpen"}, {"0BD53A0", "Mission intro"}}},
    {"Recover NOC List", {{"082C0F0", "Embassy Function"}, {"084D3D0", "Warehouse"}, {"08385D0", "K.G.B. HQ"}, {"0848260", "Security Hallway"}, {"0854EE0", "Sewage Control"},
                          {"085DCD0", "Escape (part 1)"}, {"0864460", "Escape (part 2)"}, {"086C140", "Fire Alarm"}, {"082A280", "Mission intro"},
                          {"08DE3A0", "Embassy: meet the team"}, {"08F4CB0", "Embassy: meet the team (alt)"}}},
    {"Ice Storm", {{"087D680", "Subpen"}, {"088A7C0", "Tunnel"}, {"0890060", "Mainland"}, {"089DB30", "Gunboat"}, {"087B860", "Mission intro"}, {"088F810", "Cutscene"}, {"08A2530", "Cutscene"}}},
    {"CIA Escape", {{"08A33B0", "Interrogation"}, {"08A6AA0", "Hallway and Infirmary (part 1)"}, {"08B2E60", "Hallway and Infirmary (part 2)"}, {"08B7910", "CIA Rooftop"},
                    {"08C5B10", "Terminal Room"}, {"08C8DD0", "Rooftop Escape"}, {"08B7350", "Cutscene"}, {"0BD1260", "Cutscene"}, {"0BD2840", "Cutscene"}}},
    {"Mole Hunt", {{"0871B80", "Station"}, {"08D29F0", "Train Car (part 1)"}, {"08E36D0", "Train Car (part 2)"}, {"08EE760", "Train Roof"}, {"0BCFBC0", "Cutscene"}}},
};
const std::vector<MissionGroup>& missions() { return MISSIONS; }
static bool findName(const std::string& pack, std::string& m, std::string& n) {
    for (auto& g : MISSIONS) for (auto& l : g.levels) if (l.first == pack) { m = g.name; n = l.second; return true; }
    return false;
}
std::string lvlName(const EdLevel& l) { std::string m, n; return findName(l.L->pack, m, n) ? m + ": " + n : "Cutscene (map " + std::to_string(l.L->map) + ")"; }
std::string label(const EdLevel& l) { std::string m, n; return findName(l.L->pack, m, n) ? n : "Cutscene (map " + std::to_string(l.L->map) + ")"; }
std::string levelShortName(const std::string& pack) { std::string m, n; return findName(pack, m, n) ? n : "a cutscene"; }
std::string cat(const EPl& p) { size_t h = p.label.find(" #"); return h == std::string::npos ? p.label : p.label.substr(0, h); }
std::string esc(const std::string& s) { return s; }

bool changed(const EPl& p) { return p.added < 0 && (p.x != p.ox || p.y != p.oy || p.z != p.oz || p.ry != p.ory); }
bool isDel(const EdLevel& l, const EPl& p) {
    if (p.objs.empty()) return false;
    for (int s : p.objs) if (!l.dels.count(s)) return false;
    return true;
}
static std::vector<int> objsHere(const EdLevel& l, const EPl& p) {
    std::vector<int> out;
    for (auto& s : l.L->scripts) if (s.spawn && *s.spawn == p.i && s.cls && (*s.cls == 0 || *s.cls == 1 || *s.cls == 2) && !(*s.cls == 0 && s.kind == 0)) out.push_back(s.n);
    return out;
}
static const Script* scriptOf(const EdLevel& l, int k) { for (auto& s : l.L->scripts) if (s.n == k) return &s; return nullptr; }
void applyObjs(EdLevel& l) {
    l.pl.resize(l.L->n0);
    l.props.erase(std::remove_if(l.props.begin(), l.props.end(), [](const EProp& q) { return q.added; }), l.props.end());
    for (size_t j = 0; j < l.adds.size(); j++) {
        const Added& a = l.adds[j]; int i = l.L->n0 + (int)j, sc = l.L->nScripts + (int)j;
        const EPl* t = a.place >= 0 && a.place < (int)l.pl.size() ? &l.pl[a.place] : nullptr;
        const Script* src = scriptOf(l, a.from);
        EPl p; p.i = i; p.x = a.x; p.y = a.y; p.z = a.z; p.rx = t ? t->rx : 0; p.ry = a.ry; p.rz = t ? t->rz : 0; p.added = (int)j;
        std::string sl = src ? src->label : ""; size_t par = sl.find(" ("); p.label = src ? (par == std::string::npos ? sl : sl.substr(0, par)) : "Object";
        if (src && src->label.empty()) p.label = "";
        p.roles = {"Copy of " + (src ? (src->label.empty() ? std::string("null") : src->label) : std::string("object")) + " (script " + std::to_string(a.from) + "), new script " + std::to_string(sc)};
        if (t && t->model && src && src->cls == 0) p.model = t->model;
        if (t && (t->label == "Character" || t->label == "Guard") && src && src->cls == 0) p.label = t->label;
        p.ox = p.x; p.oy = p.y; p.oz = p.z; p.ory = p.ry;
        l.pl.push_back(p);
        std::vector<EProp> extra;
        for (auto& q : l.props) if (q.p.script == a.from && !q.added) { EProp c = q; c.p.place = i; c.p.script = sc; c.added = true; extra.push_back(c); }
        l.props.insert(l.props.end(), extra.begin(), extra.end());
    }
    for (auto& p : l.pl) if (p.added < 0) p.objs = objsHere(l, p);
}
std::optional<double> tooClose(const EdLevel& l, const EPl& p) {
    if (p.label != "Guard" || (p.added < 0 && !changed(p)) || isDel(l, p)) return std::nullopt;
    std::optional<double> best;
    for (int ei : l.ethan) { const EPl& e = l.pl[ei]; double d = std::hypot((double)p.x - e.x, (double)p.z - e.z); if (d < NEAR_DIST && (!best || d < *best)) best = d; }
    return best;
}
int curOp(const EdLevel& l, int k, int off, int orig) {
    auto a = l.ops.find(k); if (a == l.ops.end()) return orig;
    auto b = a->second.find(off); return b == a->second.end() ? orig : b->second.v;
}
void setOp(EdLevel& l, int k, int off, int n, int v, int orig) {
    if (v == orig) { auto a = l.ops.find(k); if (a != l.ops.end()) { a->second.erase(off); if (a->second.empty()) l.ops.erase(a); } }
    else l.ops[k][off] = {v, n};
}
int opCount(const EdLevel& l) { int n = 0; for (auto& kv : l.ops) n += (int)kv.second.size(); return n; }
int textCount(const EdLevel& l) { return (int)(l.obj.size() + l.dlg.size()); }
/** Keep the editor's models in step with a script's settings (body, held item, object or pickup type). */
void updateModels(EdLevel& l, int k) {
    auto st = settings(*l.L, k);
    auto get = [&](const char* key) -> std::optional<int> { for (auto& x : st) if (x.key == key) return curOp(l, k, x.off, x.v); return std::nullopt; };
    const Script* sc = scriptOf(l, k);
    if (sc && sc->cls == 0 && sc->spawn && *sc->spawn >= 0 && *sc->spawn < (int)l.pl.size() && l.pl[*sc->spawn].model) {
        auto& m = *l.pl[*sc->spawn].model; auto b = get("body"), it = get("item");
        if (b) m.body = *b; if (it) m.item = *it;
    }
    for (auto& q : l.props) if (q.p.script == k && !q.added) {
        if (q.m0.empty()) q.m0 = q.p.model;
        auto o = get("object"), pk = get("pickup");
        std::optional<std::string> mk = o ? kindModel(*l.L, 1, *o) : pk ? kindModel(*l.L, 2, *pk) : std::nullopt;
        q.p.model = mk ? *mk : q.m0;
    }
}

std::string patchText() {
    std::vector<std::string> grow, filel;
    for (auto& l : D) {
        std::vector<Placement> moved;
        for (auto& p : l.pl) if (changed(p)) { Placement q; q.i = p.i; q.x = p.x; q.y = p.y; q.z = p.z; q.rx = p.rx; q.ry = p.ry; q.rz = p.rz; moved.push_back(q); }
        if (moved.empty() && l.adds.empty() && l.dels.empty() && !opCount(l) && !textCount(l) && l.bx.empty()) continue;
        LevelEdits st; st.moved = moved; if (!l.bx.empty()) st.boxes = l.bx; st.deleted.assign(l.dels.begin(), l.dels.end()); st.ops = l.ops; st.dlg = l.dlg;
        for (auto& p : l.pl) if (p.added >= 0) { const Added& a = l.adds[p.added]; st.added.push_back({a.from, a.place, p.x, p.y, p.z, p.ry}); }
        if (!l.obj.empty()) { std::vector<std::string> o; auto O = objectives(*l.L); for (size_t i = 0; i < O.size(); i++) { auto f = l.obj.find((int)i); o.push_back(f != l.obj.end() ? f->second : O[i].text); } st.obj = o; }
        auto r = levelPatch(*l.L, st);
        grow.insert(grow.end(), r.grow.begin(), r.grow.end()); filel.insert(filel.end(), r.file.begin(), r.file.end());
    }
    for (auto& kv : SC) { if (kv.second.empty()) continue; auto r = mapPatch(kv.first, kv.second);
        grow.insert(grow.end(), r.grow.begin(), r.grow.end()); filel.insert(filel.end(), r.file.begin(), r.file.end()); }
    // Sound blocks go first, then files that change size: older game versions skip both instead of misapplying their lines.
    SoundPatch sp = soundPatchLines(); bool snd = !sp.sound.empty() || !sp.rom.empty();
    std::string out = snd ? "MI64PATCH 3" : "MI64PATCH 2";
    for (auto* v : {&sp.sound, &sp.rom, &grow, &filel}) for (auto& s : *v) { out += "\n"; out += s; }
    return out + "\n";
}

// ---------- kept between runs: <config>/edits.txt ----------
static std::string hexStr(const std::string& s) { return hexOf((const uint8_t*)s.data(), 0, s.size()); }
static std::string unhex(const std::string& h) { std::string o; for (size_t i = 0; i + 1 < h.size(); i += 2) o += (char)strtol(h.substr(i, 2).c_str(), nullptr, 16); return o; }
void saveEdits() {
    std::vector<std::string> out{"MI64EDITS 1"};
    for (auto& l : D) {
        bool any = false; std::vector<std::string> ls;
        for (auto& p : l.pl) if (changed(p)) ls.push_back("move " + std::to_string(p.i) + " " + std::to_string(p.x) + " " + std::to_string(p.y) + " " + std::to_string(p.z) + " " + std::to_string(p.ry));
        for (size_t j = 0; j < l.adds.size(); j++) {
            Added a = l.adds[j]; const EPl* p = l.L->n0 + (int)j < (int)l.pl.size() ? &l.pl[l.L->n0 + j] : nullptr;
            if (p) { a.x = p->x; a.y = p->y; a.z = p->z; a.ry = p->ry; l.adds[j] = a; }
            ls.push_back("add " + std::to_string(a.from) + " " + std::to_string(a.place) + " " + std::to_string(a.x) + " " + std::to_string(a.y) + " " + std::to_string(a.z) + " " + std::to_string(a.ry));
        }
        for (int k : l.dels) ls.push_back("del " + std::to_string(k));
        for (auto& kv : l.ops) for (auto& e : kv.second) ls.push_back("op " + std::to_string(kv.first) + " " + std::to_string(e.first) + " " + std::to_string(e.second.n) + " " + std::to_string(e.second.v));
        for (auto& kv : l.obj) ls.push_back("obj " + std::to_string(kv.first) + " " + hexStr(kv.second));
        for (auto& kv : l.dlg) ls.push_back("dlg " + std::to_string(kv.first) + " " + hexStr(kv.second));
        auto bl = [](const char* k, int a, const BoxEd& b) { std::string s = std::string(k) + " " + std::to_string(a); for (int v : b.r) s += " " + std::to_string(v); return s + " " + std::to_string(b.dir); };
        for (auto& kv : l.bx.e) ls.push_back(bl("bxe", kv.first, kv.second));
        for (int d : l.bx.d) ls.push_back("bxd " + std::to_string(d));
        for (auto& a : l.bx.a) ls.push_back(bl("bxa", a.s, a.b));
        any = !ls.empty();
        if (any) { out.push_back("lvl " + l.L->pack); out.insert(out.end(), ls.begin(), ls.end()); }
    }
    auto num = [](double v) { char b[32]; snprintf(b, sizeof b, "%g", v); return std::string(b); };
    for (auto& kv : SC) {
        for (auto& e : kv.second.p) out.push_back("scp " + std::to_string(kv.first) + " " + std::to_string(e.first) + " " + num(e.second.t.dx) + " " + num(e.second.t.dy) + " " + num(e.second.t.dz) + " " + num(e.second.t.ry) + " " + (e.second.hide ? "1" : "0"));
        for (auto& c : kv.second.c) out.push_back("scc " + std::to_string(kv.first) + " " + std::to_string(c.i) + " " + num(c.t.dx) + " " + num(c.t.dy) + " " + num(c.t.dz) + " " + num(c.t.ry));
        for (auto& n : kv.second.n) out.push_back("scn " + std::to_string(kv.first) + " " + std::to_string(n.first) + " " + std::to_string(n.second.x) + " " + std::to_string(n.second.y) + " " + std::to_string(n.second.z) + " " + std::to_string(n.second.ry));
    }
    if (!carryOn) out.push_back("carry 0");
    saveSoundLines(out);
    std::string s; for (auto& x : out) { s += x; s += "\n"; }
    writeFile(configDir() + "/edits.txt", s.data(), s.size());
}
void loadEdits() {
    std::vector<uint8_t> raw; std::vector<std::string> lines;
    if (readFile(configDir() + "/edits.txt", raw)) { std::istringstream is(std::string(raw.begin(), raw.end())); std::string ln; while (std::getline(is, ln)) { if (!ln.empty() && ln.back() == '\r') ln.pop_back(); lines.push_back(ln); } }
    struct Pend { std::vector<std::array<int, 5>> moves; std::vector<Added> adds; std::vector<int> dels; std::map<int, std::map<int, OpEdit>> ops; std::map<int, std::string> obj, dlg; BoxEdits bx; };
    SC.clear(); carryOn = true; clearSel();
    std::map<std::string, Pend> P; std::string curp; std::vector<std::string> snd;
    for (auto& ln : lines) {
        std::istringstream is(ln); std::string k; is >> k;
        if (k == "lvl") is >> curp;
        else if (k == "move") { std::array<int, 5> m{}; is >> m[0] >> m[1] >> m[2] >> m[3] >> m[4]; P[curp].moves.push_back(m); }
        else if (k == "add") { Added a{}; is >> a.from >> a.place >> a.x >> a.y >> a.z >> a.ry; P[curp].adds.push_back(a); }
        else if (k == "del") { int d; is >> d; P[curp].dels.push_back(d); }
        else if (k == "op") { int s, o, n, v; is >> s >> o >> n >> v; P[curp].ops[s][o] = {v, n}; }
        else if (k == "obj" || k == "dlg") { int i; std::string h; is >> i >> h; (k == "obj" ? P[curp].obj : P[curp].dlg)[i] = unhex(h); }
        else if (k == "bxe" || k == "bxa") { int a; BoxEd b; is >> a >> b.r[0] >> b.r[1] >> b.r[2] >> b.r[3] >> b.r[4] >> b.dir; if (!is.fail()) { if (k == "bxe") P[curp].bx.e[a] = b; else P[curp].bx.a.push_back({a, b}); } }
        else if (k == "bxd") { int d; if (is >> d) P[curp].bx.d.push_back(d); }
        else if (k == "scp") { int m, i, h; PieceEd e; is >> m >> i >> e.t.dx >> e.t.dy >> e.t.dz >> e.t.ry >> h; e.hide = h != 0;
            const Scenery* S = is.fail() ? nullptr : scenery(m); if (S && i >= 0 && i < (int)S->pieces.size() && !S->pieces[i].dup) SC[m].p[i] = e; }
        else if (k == "scc") { int m; CopyEd c; is >> m >> c.i >> c.t.dx >> c.t.dy >> c.t.dz >> c.t.ry;
            const Scenery* S = is.fail() ? nullptr : scenery(m); if (S && c.i >= 0 && c.i < (int)S->pieces.size() && !S->pieces[c.i].dup) SC[m].c.push_back(c); }
        else if (k == "scn") { int m, kk; NamedEd e; is >> m >> kk >> e.x >> e.y >> e.z >> e.ry;
            const Scenery* S = is.fail() ? nullptr : scenery(m); if (S && kk >= 0 && kk < (int)S->named.size()) SC[m].n[kk] = e; }
        else if (k == "carry") { int v = 1; is >> v; carryOn = v != 0; }
        else if (k.rfind("snd", 0) == 0 || k.rfind("fx", 0) == 0) snd.push_back(ln);
    }
    D.clear();
    for (auto& L : levels()) {
        EdLevel e; e.L = &L;
        for (auto& p : L.placements) { EPl q; q.i = p.i; q.x = p.x; q.y = p.y; q.z = p.z; q.rx = p.rx; q.ry = p.ry; q.rz = p.rz; q.label = p.label; q.roles = p.roles; q.model = p.model; q.ox = p.x; q.oy = p.y; q.oz = p.z; q.ory = p.ry; e.pl.push_back(q); }
        for (auto& q : L.props) { EProp ep; ep.p = q; e.props.push_back(ep); }
        for (auto& s : L.scripts) if (s.cls == 0 && s.kind == 0) { for (int i : s.place) if (i < L.n0) e.ethan.push_back(i); break; }
        auto f = P.find(L.pack);
        if (f != P.end()) {
            for (auto& m : f->second.moves) if (m[0] >= 0 && m[0] < (int)e.pl.size()) { auto& q = e.pl[m[0]]; q.x = m[1]; q.y = m[2]; q.z = m[3]; q.ry = m[4]; }
            e.ops = f->second.ops; e.obj = f->second.obj; e.dlg = f->second.dlg;
        }
        D.push_back(std::move(e));
    }
    for (auto& e : D) {
        for (auto& kv : e.ops) updateModels(e, kv.first);
        auto f = P.find(e.L->pack);
        if (f != P.end()) {
            for (auto& a : f->second.adds) if (canCopy(*e.L, a.from)) e.adds.push_back(a);
            for (int k : f->second.dels) if (k >= 0 && k < e.L->nScripts) e.dels.insert(k);
            int n0 = (int)e.L->boxes.size(); const BoxEdits& B = f->second.bx;
            for (auto& kv : B.e) if (kv.first >= 0 && kv.first < n0) e.bx.e[kv.first] = kv.second;
            for (int d : B.d) if (d >= 0 && d < n0) e.bx.d.push_back(d);
            for (auto& a : B.a) if (a.s >= 0 && a.s < n0) e.bx.a.push_back(a);
        }
        applyObjs(e);
    }
    loadSounds(snd);
}
void undoAll() {
    for (auto& l : D) {
        std::vector<int> ks; for (auto& kv : l.ops) ks.push_back(kv.first);
        l.ops.clear(); l.obj.clear(); l.dlg.clear();
        for (int k : ks) updateModels(l, k);
        l.adds.clear(); l.dels.clear(); applyObjs(l);
        for (auto& p : l.pl) { p.x = p.ox; p.y = p.oy; p.z = p.oz; p.ry = p.ory; }
        l.bx = BoxEdits();
    }
    SC.clear(); clearSel(); mapEdited3d();
    SE = SoundEdits();
    picked = -1; saveEdits();
}

}  // namespace app
