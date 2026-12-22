// Level packs: placements, collision boxes, scripts with their labels, and spawned props.
#include "core.h"
#include <algorithm>
#include <cmath>
#include <functional>

namespace mi64 {

static std::vector<Level> g_levels;
static bool g_levelsDone = false;
static std::map<int, std::vector<struct MapName>> g_mapNames;
static std::unordered_map<std::string, int> g_dofNames;
static bool g_dofDone = false;
void clearScriptCaches();
void clearGfxCaches();
void clearSoundCaches();
void clearLevelCaches() { g_levels.clear(); g_levelsDone = false; g_mapNames.clear(); g_dofNames.clear(); g_dofDone = false; clearScriptCaches(); clearGfxCaches(); clearSoundCaches(); }

std::optional<double> water(int map) { if (map == 2) return -100.0; return std::nullopt; }

static std::string latin1(const uint8_t* b, size_t n) { return std::string((const char*)b, n); }

std::vector<Bytes> records(const Bytes& blob) {
    std::vector<Bytes> out;
    if (blob.size() < 12) return out;
    int cnt = u16(blob.data(), 8);
    std::vector<uint32_t> offs;
    for (int i = 0; i < cnt; i++) offs.push_back(u32(blob.data(), 12 + 4 * i));
    offs.push_back((uint32_t)blob.size());
    for (int i = 0; i < cnt; i++) {
        uint32_t a = std::min<uint32_t>(offs[i], blob.size()), b = std::min<uint32_t>(std::max(offs[i + 1], a), blob.size());
        out.emplace_back(blob.begin() + a, blob.begin() + b);
    }
    return out;
}

// ---------- script patterns (byte-for-byte the web editor's regular expressions) ----------
struct Desc { int size = 0; std::optional<int> kind, cls, spawn, body, item; std::vector<int> place; };
static inline bool isPush(uint8_t c) { return c == 0x05 || c == 0x09; }
static inline int sv(const uint8_t* s, size_t i) { return le16s(s, i); }

static Desc describe(const Bytes& rec) {
    Desc out; out.size = (int)rec.size();
    if (rec.size() < 2) return out;
    size_t h = u16(rec.data(), 0);
    if (h > rec.size()) h = rec.size();
    const uint8_t* s = rec.data() + h; size_t n = rec.size() - h;
    // create: PUSH PUSH 05 65 00 3E (first)
    for (size_t i = 0; i + 10 <= n; i++)
        if (isPush(s[i]) && isPush(s[i + 3]) && s[i + 6] == 0x05 && s[i + 7] == 0x65 && s[i + 8] == 0x00 && s[i + 9] == 0x3E) { out.kind = sv(s, i + 1); out.cls = sv(s, i + 4); break; }
    // store: 05 xx xx 09 yy yy 28 3B (global, non-overlapping)
    std::map<int, int> stores;
    for (size_t i = 0; i + 8 <= n;) {
        if (s[i] == 0x05 && s[i + 3] == 0x09 && s[i + 6] == 0x28 && s[i + 7] == 0x3B) { int loc = le16u(s, i + 4); if (!stores.count(loc)) stores[loc] = sv(s, i + 1); i += 8; }
        else i++;
    }
    std::vector<std::pair<size_t, int>> hits;
    // place: PUSH 07 ?? 05 67 00 3E
    for (size_t i = 0; i + 10 <= n;) {
        if (isPush(s[i]) && s[i + 3] == 0x07 && s[i + 6] == 0x05 && s[i + 7] == 0x67 && s[i + 8] == 0x00 && s[i + 9] == 0x3E) { hits.push_back({i, sv(s, i + 1)}); i += 10; }
        else i++;
    }
    // placeLocal: 07 loc 07 ?? 05 67 00 3E
    for (size_t i = 0; i + 10 <= n;) {
        if (s[i] == 0x07 && s[i + 3] == 0x07 && s[i + 6] == 0x05 && s[i + 7] == 0x67 && s[i + 8] == 0x00 && s[i + 9] == 0x3E) { int loc = le16u(s, i + 1); auto it = stores.find(loc); if (it != stores.end()) hits.push_back({i, it->second}); i += 10; }
        else i++;
    }
    std::stable_sort(hits.begin(), hits.end(), [](auto& a, auto& b) { return a.first < b.first; });
    for (auto& hv : hits) if (std::find(out.place.begin(), out.place.end(), hv.second) == out.place.end()) out.place.push_back(hv.second);
    if (!hits.empty()) {
        size_t pos = hits[0].first; out.spawn = hits[0].second;
        for (size_t k = 1; k < hits.size(); k++) { if (hits[k].first - pos > 16) break; pos = hits[k].first; out.spawn = hits[k].second; }
    }
    for (size_t i = 0; i + 10 <= n; i++)
        if (isPush(s[i]) && s[i + 3] == 0x07 && s[i + 6] == 0x05 && s[i + 7] == 0x66 && s[i + 8] == 0x00 && s[i + 9] == 0x3E) { out.body = sv(s, i + 1); break; }
    for (size_t i = 0; i + 10 <= n; i++)
        if (isPush(s[i]) && s[i + 3] == 0x07 && s[i + 6] == 0x05 && s[i + 7] == 0x6B && s[i + 8] == 0x00 && s[i + 9] == 0x3E) { out.item = sv(s, i + 1); break; }
    return out;
}
struct POp { size_t at; char kind; char axis; int v; };   // kind 'a' adjust, 's' stack
static std::vector<POp> propOps(const Bytes& rec) {
    std::vector<POp> ops;
    if (rec.size() < 2) return ops;
    size_t h = std::min<size_t>(u16(rec.data(), 0), rec.size());
    const uint8_t* s = rec.data() + h; size_t n = rec.size() - h;
    for (size_t i = 0; i + 18 <= n;) {
        int v; bool head = false;
        if (s[i] == 0x05) { v = sv(s, i + 1); head = true; }
        else if (s[i] == 0x09 && s[i + 2] == 0x00) { v = s[i + 1]; head = true; }
        else v = 0;
        const uint8_t* t = s + i + 3;
        if (head && t[0] == 0x07 && t[3] == 0x05 && t[5] == 0x00 && t[6] == 0x51 && t[8] == 0x07 && t[11] == 0x05 && t[13] == 0x00 && t[14] == 0x3E) {
            int axis = t[4], op = t[7], nat = t[12];
            if ((nat == 0x88 || nat == 0x89 || nat == 0x8A) && axis >= 3 && axis <= 5 && (op == 0x19 || op == 0x1A))
                ops.push_back({i, 'a', "xyz"[axis - 3], op == 0x1A ? v : -v});
            i += 18;
        } else i++;
    }
    for (size_t i = 0; i + 10 <= n;) {
        if (s[i] == 0x09 && s[i + 2] == 0x00 && s[i + 3] == 0x07 && s[i + 6] == 0x05 && s[i + 7] == 0xCB && s[i + 8] == 0x00 && s[i + 9] == 0x3E) { ops.push_back({i, 's', 0, s[i + 1]}); i += 10; }
        else i++;
    }
    std::stable_sort(ops.begin(), ops.end(), [](const POp& a, const POp& b) { return a.at < b.at; });
    return ops;
}

// ---------- level packs ----------
static std::vector<Placement> placements(const Bytes& b) {
    std::vector<Placement> res;
    if (b.size() < 8) return res;
    uint32_t n = u32(b.data(), 0), off = u32(b.data(), 4);
    if (!(off >= 16 && off < b.size() && (uint64_t)off + (uint64_t)n * 14 <= b.size())) return res;
    for (uint32_t i = 0; i < n; i++) {
        size_t p = off + 14 * i; Placement P;
        P.i = i; P.x = s16(b.data(), p + 2); P.y = s16(b.data(), p + 4); P.z = s16(b.data(), p + 6);
        P.rx = s16(b.data(), p + 8); P.ry = s16(b.data(), p + 10); P.rz = s16(b.data(), p + 12); P.type = s16(b.data(), p);
        res.push_back(P);
    }
    return res;
}
static std::vector<std::array<double, 7>> boxes(const Bytes* b) {
    std::vector<std::array<double, 7>> res;
    if (!b || b->size() < 12) return res;
    uint32_t n = u32(b->data(), 8);
    for (uint32_t i = 0; i < n; i++) {
        size_t p = 0x14 + 16 * i; if (p + 16 > b->size()) break;
        uint32_t fb = u32(b->data(), p + 12); float f; memcpy(&f, &fb, 4);
        res.push_back({(double)s16(b->data(), p), (double)s16(b->data(), p + 2), (double)s16(b->data(), p + 4), (double)s16(b->data(), p + 6),
                       (double)s16(b->data(), p + 8), (double)s16(b->data(), p + 10), jsRound(f * 1000.0) / 1000.0});
    }
    return res;
}
struct MapName { std::string name; int x, y, z; int ry; };
static const std::vector<MapName>& mapNames(int m) {
    auto it = g_mapNames.find(m); if (it != g_mapNames.end()) return it->second;
    std::vector<MapName> out;
    const Bytes* mb = file(ARC_MAPS, m);
    if (mb && mb->size() >= 8) {
        uint32_t st = u32(mb->data(), 4) & 0xFFFFFF;
        while (st + 44 <= mb->size()) {
            std::string nm; for (int k = 0; k < 20 && (*mb)[st + k]; k++) nm += (char)(*mb)[st + k];
            // ^[A-Za-z0-9_]+\.(DOF|dof)$
            size_t dot = nm.rfind('.');
            bool ok = dot != std::string::npos && dot > 0 && (nm.substr(dot) == ".DOF" || nm.substr(dot) == ".dof");
            for (size_t k = 0; ok && k < dot; k++) { char c = nm[k]; if (!(isalnum((unsigned char)c) || c == '_')) ok = false; }
            if (!ok) break;
            int32_t ryb = i32(mb->data(), st + 36); float f = 0; if (ryb) memcpy(&f, &ryb, 4);
            double r = ryb ? jsRound(f) : 0; double md = std::fmod(r, 360.0); md = std::fmod(md + 360.0, 360.0);
            out.push_back({nm, i32(mb->data(), st + 20), i32(mb->data(), st + 24), i32(mb->data(), st + 28), (int)md});
            st += 44;
        }
    }
    return g_mapNames[m] = out;
}
static const std::unordered_map<std::string, int>& modelNames() {
    if (g_dofDone) return g_dofNames;
    g_dofDone = true;
    const Archive& A = archive(ARC_MODELS); const Bytes& R = rom();
    size_t p = 0;
    for (auto& e : A.ents) p = std::max<size_t>(p, (size_t)A.off + e.o + e.ps);
    for (uint32_t i = 0; i < A.n && p < R.size() && R[p] == 0x49; i++) {
        size_t j = p + 2; while (j < R.size() && R[j]) j++;
        std::string nm((const char*)&R[p + 2], j - (p + 2));
        if (!nm.empty()) g_dofNames[nm] = i;
        p = j + 1;
    }
    return g_dofNames;
}

static const std::map<int, std::string> PROPN = {{0, "Crate"}, {10, "Door"}, {11, "Door"}};
static int rankOf(const std::string& l) {
    if (l == "Waypoint") return 6; if (l == "Ethan start") return 0; if (l == "Guard") return 1; if (l == "Character") return 2;
    if (l == "Trigger zone") return 3; if (l == "Object") return 4; if (l == "Item") return 5; return 99;
}
static std::vector<Script> labelScripts(const std::vector<Bytes>& recs, std::vector<Placement>& pls) {
    std::vector<Script> scripts;
    std::vector<int> rankv(pls.size(), -1);
    std::vector<bool> hasLabel(pls.size(), false);
    for (size_t k = 0; k < recs.size(); k++) {
        Desc d = describe(recs[k]);
        std::optional<int> c = d.cls, kind = d.kind;
        std::string lab; bool hasLab = true;
        if (c == 0 && kind == 0) lab = "Ethan start";
        else if (c == 0) lab = d.size > 3000 ? "Guard" : "Character";
        else if (c == 1) lab = "Object";
        else if (c == 2) lab = "Item";
        else if (c == 4) lab = "Trigger zone";
        else hasLab = false;
        std::string name = lab;
        if (c == 1) { auto it = kind ? PROPN.find(*kind) : PROPN.end(); name = it != PROPN.end() ? it->second : "Object #" + (kind ? std::to_string(*kind) : std::string("undefined")); }
        if (c == 2) name = "Item #" + (kind ? std::to_string(*kind) : std::string("undefined"));
        Script S; S.n = (int)k; S.cls = c; S.kind = kind; S.size = d.size; S.place = d.place; S.spawn = d.spawn; S.label = hasLab || c == 1 || c == 2 ? name : std::string();
        scripts.push_back(S);
        if (c == 0) {
            auto f = effective(recs[k]);
            auto b = f.find(0x66), it = f.find(0x6B);
            if (b != f.end() && !b->second.args.empty() && b->second.args[0].known) d.body = b->second.args[0].v;
            if (it != f.end() && !it->second.args.empty() && it->second.args[0].known) d.item = it->second.args[0].v;
        }
        if (c == 0 && d.spawn && *d.spawn >= 0 && *d.spawn < (int)pls.size() && d.body && !pls[*d.spawn].model)
            pls[*d.spawn].model = ModelRef{*d.body, d.item};
        if (!hasLab) continue;
        for (int i : d.place) {
            if (!(i >= 0 && i < (int)pls.size())) continue;
            Placement& P = pls[i]; P.scripts.push_back((int)k);
            std::string role = d.spawn && i == *d.spawn ? name : "Waypoint";
            P.roles.push_back(role + " (script " + std::to_string(k) + ")");
            std::string l2 = d.spawn && i == *d.spawn ? lab : "Waypoint";
            if (!hasLabel[i] || rankOf(l2) < rankv[i]) { P.label = role; rankv[i] = rankOf(l2); hasLabel[i] = true; }
        }
    }
    for (size_t i = 0; i < pls.size(); i++) if (!hasLabel[i]) pls[i].label = "Marker";
    return scripts;
}
// Labels for scripts that have no class label (logic): JS keeps label null for them.

struct PInfo { std::string model, name; Desc d; std::optional<MapName> nm; std::vector<POp> ops; };
struct PBase { bool ok = false; std::optional<int> place, nk; double dx = 0, dy = 0, dz = 0, x = 0, y = 0, z = 0, ry = 0; bool hasRy = false; double wy = 0; int script = 0; std::string model, label; };
static std::string pad3(int v) { char s[16]; snprintf(s, sizeof s, "%03d", v); return s; }

static std::vector<Prop> buildProps(const std::vector<Bytes>& recs, const std::vector<Placement>& pls, const std::vector<MapName>& mnames) {
    const auto& names = modelNames();
    std::map<int, PInfo> info;
    for (size_t k = 0; k < recs.size(); k++) {
        Desc d = describe(recs[k]);
        if (d.cls == 1 && d.kind && *d.kind >= 0 && *d.kind < (int)mnames.size()) {
            const MapName& nm = mnames[*d.kind]; auto it = names.find(nm.name);
            if (it == names.end()) continue;
            info[(int)k] = {"dof_" + pad3(it->second), nm.name.substr(0, nm.name.size() - 4), d, nm, propOps(recs[k])};
        } else if (d.cls == 2 && d.kind && *d.kind >= 0 && *d.kind < 59) {
            if (d.spawn && *d.spawn >= 0 && *d.spawn < (int)pls.size() && pls[*d.spawn].model) continue;
            info[(int)k] = {"itm_" + pad3(*d.kind), "Item " + std::to_string(*d.kind), d, std::nullopt, {}};
        }
    }
    std::map<int, PBase> out;
    std::function<PBase*(int, int)> resolve = [&](int k, int depth) -> PBase* {
        auto f = out.find(k); if (f != out.end()) return f->second.ok ? &f->second : nullptr;
        PInfo& I = info[k]; PBase base; double by;
        auto sp = I.d.spawn;
        if (sp && *sp >= 0 && *sp < (int)pls.size()) { base.place = *sp; by = pls[*sp].y; }
        else if (I.nm) { base.x = I.nm->x; base.y = I.nm->y; base.z = I.nm->z; base.ry = I.nm->ry; base.hasRy = true; by = I.nm->y; base.nk = I.d.kind; }
        else { out[k] = PBase(); return nullptr; }
        for (auto& op : I.ops) {
            if (op.kind == 'a') {
                double& t = base.place ? (op.axis == 'x' ? base.dx : op.axis == 'y' ? base.dy : base.dz) : (op.axis == 'x' ? base.x : op.axis == 'y' ? base.y : base.z);
                t += op.v;
            } else if (op.kind == 's' && info.count(op.v) && depth < 20) {
                PBase* under = resolve(op.v, depth + 1);
                const Mesh* bm = under ? model(info[op.v].model) : nullptr;
                if (under && bm) {
                    double top = under->wy + (bm->bbox[4] - bm->bbox[1]);
                    if (base.place) base.dy = top - by; else base.y = top;
                }
            }
        }
        base.script = k; base.model = I.model; base.label = I.name; base.ok = true;
        base.wy = base.place ? by + base.dy : base.y;
        out[k] = base; return &out[k];
    };
    std::vector<Prop> res;
    for (auto& kv : info) {
        PBase* p = resolve(kv.first, 0);
        if (!p) continue;
        Prop q; q.script = p->script; q.model = p->model; q.label = p->label; q.place = p->place; q.nk = p->nk;
        q.dx = p->dx; q.dy = p->dy; q.dz = p->dz; q.x = p->x; q.y = p->y; q.z = p->z; q.ry = p->ry;
        res.push_back(q);
    }
    return res;
}

static std::vector<uint32_t> findArchives() {
    std::vector<uint32_t> out; const Bytes& R = rom();
    for (size_t i = 0; i + 8 < R.size(); i += 4) {
        if (R[i] != 0x42 || R[i + 1] != 0x75 || R[i + 2] != 0x72 || R[i + 3] != 0x70) continue;
        uint32_t n = u32(R.data(), i + 4); if (!(n > 0 && n < 4096)) continue;
        bool ok = true;
        for (uint32_t k = 0; k < n && ok; k++) {
            size_t p = i + 8 + 20 * k; if (p + 20 > R.size()) { ok = false; break; }
            uint32_t ps = u32(R.data(), p + 4), z = u32(R.data(), p + 8), o = u32(R.data(), p + 12);
            ok = z == 0 && o >= 8 + n * 20 && (uint64_t)i + o + ps <= R.size();
        }
        if (ok) out.push_back((uint32_t)i);
    }
    return out;
}
static std::vector<std::string> strings(const Bytes* b) {
    std::vector<std::string> out; if (!b) return out;
    std::string s;
    auto flush = [&]() { size_t j = 0; while (j < s.size() && (unsigned char)s[j] <= 0x1F) j++; std::string t = s.substr(j); if (t.size() >= 3) out.push_back(t); s.clear(); };
    for (uint8_t c : *b) { if (c == 0) flush(); else s += (char)c; }
    flush();
    return out;
}
static bool parseMapNumber(const Bytes* b, int& m) {
    if (!b) return false;
    size_t i = 0; auto ws = [](uint8_t c) { return c == 9 || c == 10 || c == 11 || c == 12 || c == 13 || c == 32 || c == 0xA0; };
    while (i < b->size() && ws((*b)[i])) i++;
    bool neg = false; if (i < b->size() && ((*b)[i] == '-' || (*b)[i] == '+')) { neg = (*b)[i] == '-'; i++; }
    if (i >= b->size() || !isdigit((*b)[i])) return false;
    long v = 0; while (i < b->size() && isdigit((*b)[i]) && v < 100000000) v = v * 10 + ((*b)[i++] - '0');
    if (neg) v = -v;
    if (v < 0) return false;
    m = (int)v; return true;
}

std::vector<Level>& levels() {
    if (g_levelsDone) return g_levels;
    g_levelsDone = true;
    for (uint32_t a : findArchives()) {
        const Archive& A = archive(a); if (A.n < 9) continue;
        const Bytes* f1 = file(a, 1); if (!f1 || f1->size() < 4 || memcmp(f1->data(), "SOOL", 4) != 0) continue;
        int m; if (!parseMapNumber(file(a, 0), m)) continue;
        const Bytes* mf = file(ARC_MAPS, m); if (!mf || mf->size() < 4096) continue;
        const Bytes* b3 = file(a, 3); if (!b3) continue;
        Level L; L.pack = hex7(a); L.packOff = a; L.map = m; L.objectives = strings(file(a, 8));
        L.placements = placements(*b3); L.boxes = boxes(file(a, 4));
        auto recs = records(*f1);
        L.scripts = labelScripts(recs, L.placements);
        L.n0 = (int)L.placements.size(); L.nScripts = (int)recs.size();
        L.props = buildProps(recs, L.placements, mapNames(m));
        g_levels.push_back(std::move(L));
    }
    return g_levels;
}

std::optional<std::string> kindModel(const Level& l, int cls, int kind) {
    if (cls == 2) { if (kind >= 0 && kind < 59) return "itm_" + pad3(kind); return std::nullopt; }
    const auto& mn = mapNames(l.map); if (kind < 0 || kind >= (int)mn.size()) return std::nullopt;
    auto it = modelNames().find(mn[kind].name); if (it == modelNames().end()) return std::nullopt;
    return "dof_" + pad3(it->second);
}
std::vector<Kind> objectKinds(const Level& l) {
    std::vector<Kind> out; const auto& mn = mapNames(l.map);
    for (size_t i = 0; i < mn.size(); i++) {
        std::string n = mn[i].name; if (n.size() >= 4) { std::string e = n.substr(n.size() - 4); for (auto& c : e) c = tolower(c); if (e == ".dof") n = n.substr(0, n.size() - 4); }
        out.push_back({(int)i, n});
    }
    return out;
}
Desc describeRec(const Bytes& r) { return describe(r); }
bool canCopy(const Level& l, int k) {
    const Script* sc = nullptr; for (auto& s : l.scripts) if (s.n == k) { sc = &s; break; }
    if (!sc || !sc->cls || !(*sc->cls == 0 || *sc->cls == 1 || *sc->cls == 2) || (*sc->cls == 0 && sc->kind == 0)) return false;
    Desc d = describe(recordOf(l, k));
    return d.spawn && *d.spawn >= 0 && *d.spawn < (int)l.placements.size();
}
std::optional<int> spawnOf(const Level& l, int k) { return describe(recordOf(l, k)).spawn; }

}  // namespace mi64
