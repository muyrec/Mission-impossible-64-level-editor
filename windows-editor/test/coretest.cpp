// Dumps what the C++ core reads from the ROM, in the same text format as test/dump.js does for the web editor.
// Usage: coretest <rom> [levels|gfx|script|sound|patch <spec>|scen [<spec>]]
#include "../src/core.h"
#include <cstdio>
#include <fstream>
#include <sstream>
#include <cmath>
using namespace mi64;
static std::string J(double v) { if (std::isnan(v)) return "NaN"; if (v == (long long)v) return std::to_string((long long)v); char s[64]; snprintf(s, sizeof s, "%.6f", v); return s; }
static std::string Q(const std::string& s) { std::string o = "\""; for (unsigned char c : s) { if (c == '"' || c == '\\') { o += '\\'; o += c; } else if (c < 32 || c > 126) { char h[8]; snprintf(h, sizeof h, "\\x%02x", c); o += h; } else o += c; } return o + "\""; }
static std::string crcF(const std::vector<float>& v) { std::vector<uint8_t> b; for (float f : v) { char s[32]; snprintf(s, sizeof s, "%.3f,", f); b.insert(b.end(), s, s + strlen(s)); } return crc32hex(b); }
int main(int argc, char** argv) {
    if (argc < 2) { fprintf(stderr, "usage: coretest <rom> [levels|gfx|script|sound|patch <spec>|scen [<spec>]]\n"); return 1; }
    std::ifstream f(argv[1], std::ios::binary); Bytes rom((std::istreambuf_iterator<char>(f)), {});
    loadRom(rom);
    std::string what = argc > 2 ? argv[2] : "levels";
    auto& L = levels();
    if (what == "levels") {
        printf("levels %zu\n", L.size());
        for (auto& l : L) {
            printf("L %s map %d pl %zu sc %zu props %zu boxes %zu obj %zu\n", l.pack.c_str(), l.map, l.placements.size(), l.scripts.size(), l.props.size(), l.boxes.size(), l.objectives.size());
            for (auto& o : l.objectives) printf(" o %s\n", Q(o).c_str());
            for (auto& s : l.scripts) { printf(" s %d cls %s kind %s size %d spawn %s label %s place", s.n, s.cls ? J(*s.cls).c_str() : "u", s.kind ? J(*s.kind).c_str() : "u", s.size, s.spawn ? J(*s.spawn).c_str() : "n", Q(s.label).c_str()); for (int p : s.place) printf(" %d", p); printf("\n"); }
            for (auto& p : l.placements) { printf(" p %d %d %d %d %d %d %d %s", p.i, p.x, p.y, p.z, p.rx, p.ry, p.rz, Q(p.label).c_str()); if (p.model) printf(" model %d %s", p.model->body, p.model->item ? J(*p.model->item).c_str() : "n"); for (auto& r : p.roles) printf(" |%s", r.c_str()); printf("\n"); }
            for (auto& q : l.props) printf(" q %d %s %s %s %s %s %s %s %s %s %s\n", q.script, q.model.c_str(), Q(q.label).c_str(), q.place ? J(*q.place).c_str() : "n", J(q.dx).c_str(), J(q.dy).c_str(), J(q.dz).c_str(), J(q.x).c_str(), J(q.y).c_str(), J(q.z).c_str(), J(q.ry).c_str());
            for (auto& b : l.boxes) printf(" b %s %s %s %s %s %s %s\n", J(b[0]).c_str(), J(b[1]).c_str(), J(b[2]).c_str(), J(b[3]).c_str(), J(b[4]).c_str(), J(b[5]).c_str(), J(b[6]).c_str());
        }
    } else if (what == "gfx") {
        std::set<int> maps; for (auto& l : L) maps.insert(l.map);
        for (int m : maps) {
            const Mesh* M = mesh3d(m); const Map2D* D = map2d(m);
            printf("M %d tris %d bbox %s %s %s %s %s %s tex %zu groups %zu", m, M ? M->tris : -1, J(M->bbox[0]).c_str(), J(M->bbox[1]).c_str(), J(M->bbox[2]).c_str(), J(M->bbox[3]).c_str(), J(M->bbox[4]).c_str(), J(M->bbox[5]).c_str(), M->textures.size(), M->groups.size());
            if (D) printf(" 2d %d %d %s %s %s %s %d", D->w, D->h, J(D->x0).c_str(), J(D->x1).c_str(), J(D->z0).c_str(), J(D->z1).c_str(), D->tris);
            printf("\n");
            for (auto& t : M->textures) printf(" t %d %d %d %d %d %s\n", t.w, t.h, t.cms, t.cmt, t.alpha, crc32hex(t.rgba).c_str());
            for (auto& g : M->groups) printf(" g %d %d %s %s %s\n", g.tex, g.n, crcF(g.pos).c_str(), crc32hex(g.col).c_str(), crcF(g.uv).c_str());
        }
        std::set<std::string> keys; for (auto& l : L) { for (auto& p : l.placements) if (p.model) { char k[16]; snprintf(k, 16, "chr_%03d", p.model->body); keys.insert(k); if (p.model->item) { snprintf(k, 16, "chr_%03d", *p.model->item); keys.insert(k); } } for (auto& q : l.props) keys.insert(q.model); }
        for (auto& k : keys) { const Mesh* M = model(k); if (!M) { printf("D %s null\n", k.c_str()); continue; }
            printf("D %s tris %d bbox %s %s %s %s %s %s tex %zu\n", k.c_str(), M->tris, J(M->bbox[0]).c_str(), J(M->bbox[1]).c_str(), J(M->bbox[2]).c_str(), J(M->bbox[3]).c_str(), J(M->bbox[4]).c_str(), J(M->bbox[5]).c_str(), M->textures.size());
            for (auto& g : M->groups) printf(" g %d %d %s %s %s\n", g.tex, g.n, crcF(g.pos).c_str(), crc32hex(g.col).c_str(), crcF(g.uv).c_str()); }
    } else if (what == "script") {
        for (auto& l : L) {
            auto& D = dialogue(l);
            printf("DLG %s lines %zu loose %d size %zu\n", l.pack.c_str(), D.lines.size(), D.loose, D.size);
            for (auto& x : D.lines) { printf(" d %d %d %s", x.off, x.len, Q(x.text).c_str()); for (auto& r : x.refs) printf(" %d:%d:%d", r.k, r.off, r.n); printf("\n"); }
            for (auto& o : objectives(l)) printf(" ob %d %s\n", o.flag, Q(o.text).c_str());
            for (auto& s : l.scripts) {
                auto st = settings(l, s.n); for (auto& x : st) printf(" set %d %s %d %d %d\n", s.n, x.key.c_str(), x.v, x.off, x.n);
                printf(" cc %d %d\n", s.n, (int)canCopy(l, s.n));
            }
            for (auto& k : objectKinds(l)) printf(" kind %d %s %s\n", k.v, k.name.c_str(), kindModel(l, 1, k.v).value_or("null").c_str());
        }
        auto& C = catalog();
        for (auto* v : {&C.body, &C.item, &C.anim}) for (auto& e : *v) printf("cat %d %d %s %s\n", e.v, e.count, e.pack.c_str(), Q(e.who).c_str());
        // listings of every script in two levels
        for (auto& l : L) if (l.pack == "0BE1E00" || l.pack == "082C0F0") for (int k = 0; k < l.nScripts; k++) {
            Listing li = decompile(recordOf(l, k), &l); if (!li.ok) { printf("X %s %d null\n", l.pack.c_str(), k); continue; }
            printf("X %s %d %d %d\n", l.pack.c_str(), k, li.start, li.end);
            for (auto& ln : li.lines) { printf("  %d%s ", ln.a, ln.label ? ":" : ""); for (auto& t : ln.toks) { if (t.t == 's' || t.t == 'v') printf("%s", t.s.c_str()); else if (t.t == 'n') printf("{%d@%d/%d}", t.v, t.off, t.n); else if (t.t == 'L') printf("L%d", t.to); else if (t.t == 'c') printf(" //%s", Q(t.s).c_str()); } printf("\n"); }
        }
    } else if (what == "patch") {
        // edits from a spec file: lvl/move/add/del/op/dlg/obj lines
        std::ifstream sp(argv[3]); std::string line; std::map<std::string, LevelEdits> E; std::string cur;
        while (std::getline(sp, line)) {
            std::istringstream is(line); std::string k; is >> k;
            if (k == "lvl") is >> cur;
            else if (k == "move") { Placement p; is >> p.i >> p.x >> p.y >> p.z >> p.ry; for (auto& l : L) if (l.pack == cur) { p.rx = l.placements[p.i].rx; p.rz = l.placements[p.i].rz; } E[cur].moved.push_back(p); }
            else if (k == "add") { Added a; is >> a.from >> a.place >> a.x >> a.y >> a.z >> a.ry; E[cur].added.push_back(a); }
            else if (k == "del") { int d; is >> d; E[cur].deleted.push_back(d); }
            else if (k == "op") { int s, o, n, v; is >> s >> o >> n >> v; E[cur].ops[s][o] = {v, n}; }
            else if (k == "dlg") { int o; is >> o; std::string t; std::getline(is, t); E[cur].dlg[o] = utf8ToLatin1(t.substr(1)); }
            else if (k == "obj") { int i; is >> i; std::string t; std::getline(is, t); for (auto& l : L) if (l.pack == cur) { if (!E[cur].obj) { E[cur].obj = std::vector<std::string>(); for (auto& o : objectives(l)) E[cur].obj->push_back(o.text); } (*E[cur].obj)[i] = utf8ToLatin1(t.substr(1)); } }
        }
        for (auto& l : L) { auto f = E.find(l.pack); if (f == E.end()) continue; auto P = levelPatch(l, f->second); for (auto& s : P.grow) printf("%s\n", s.c_str()); for (auto& s : P.file) printf("%s\n", s.c_str()); }
    } else if (what == "scen") {
        // scenery of every map, then patches for the edits in a spec file: map/piece/copy/named and lvl/boxe/boxd/boxa lines
        std::set<int> maps; for (auto& l : L) maps.insert(l.map);
        for (int m : maps) { const Scenery* S = scenery(m); if (!S) { printf("S %d null\n", m); continue; }
            printf("S %d pieces %zu cells %zu named %zu\n", m, S->pieces.size(), S->cells.size(), S->named.size());
            for (auto& p : S->pieces) { std::vector<uint8_t> tb; for (auto& t : p.tris) for (auto& v : t) { char b[64]; snprintf(b, sizeof b, "%g,%g,%g;", v.x, v.y, v.z); tb.insert(tb.end(), b, b + strlen(b)); }
                printf(" p %d %u %u %u %zu %d %d %d %s %s %s %s %s %s %zu %s\n", p.i, p.node, p.dl, p.end, p.runs.size(), (int)p.lit, (int)p.dup, p.cell, J(p.bb[0]).c_str(), J(p.bb[1]).c_str(), J(p.bb[2]).c_str(), J(p.bb[3]).c_str(), J(p.bb[4]).c_str(), J(p.bb[5]).c_str(), p.tris.size(), crc32hex(tb).c_str()); }
            for (auto& o : S->named) printf(" n %d %u %s %d %d %d %d\n", o.k, o.off, o.name.c_str(), o.x, o.y, o.z, o.ry);
        }
        if (argc < 4) return 0;
        std::ifstream sp(argv[3]); std::string line; std::map<int, SceneryEdits> SE; std::map<std::string, BoxEdits> BE; int cm = -1; std::string cp;
        while (std::getline(sp, line)) {
            std::istringstream is(line); std::string k; is >> k;
            if (k == "map") is >> cm;
            else if (k == "piece") { int i, h; PieceEd e; is >> i >> e.t.dx >> e.t.dy >> e.t.dz >> e.t.ry >> h; e.hide = h; SE[cm].p[i] = e; }
            else if (k == "copy") { CopyEd c; is >> c.i >> c.t.dx >> c.t.dy >> c.t.dz >> c.t.ry; SE[cm].c.push_back(c); }
            else if (k == "named") { int kk; NamedEd e; is >> kk >> e.x >> e.y >> e.z >> e.ry; SE[cm].n[kk] = e; }
            else if (k == "lvl") is >> cp;
            else if (k == "boxe") { int i; BoxEd b; is >> i >> b.r[0] >> b.r[1] >> b.r[2] >> b.r[3] >> b.r[4] >> b.dir; BE[cp].e[i] = b; }
            else if (k == "boxd") { int i; is >> i; BE[cp].d.push_back(i); }
            else if (k == "boxa") { BoxAdd a; is >> a.s >> a.b.r[0] >> a.b.r[1] >> a.b.r[2] >> a.b.r[3] >> a.b.r[4] >> a.b.dir; BE[cp].a.push_back(a); }
        }
        for (auto& kv : SE) { auto P = mapPatch(kv.first, kv.second); printf("MAP %d\n", kv.first); for (auto& s : P.grow) printf("%s\n", s.c_str()); for (auto& s : P.file) printf("%s\n", s.c_str()); }
        for (auto& l : L) { auto f = BE.find(l.pack); if (f == BE.end()) continue; LevelEdits st; st.boxes = f->second; auto P = levelPatch(l, st); printf("LVL %s\n", l.pack.c_str()); for (auto& s : P.grow) printf("%s\n", s.c_str()); for (auto& s : P.file) printf("%s\n", s.c_str()); }
    } else if (what == "sound") {
        for (std::string id : {"fx", "mus"}) {
            auto& B = soundBank(id); printf("bank %s %d tbl %x\n", id.c_str(), B.n, B.tbl);
            for (auto& s : B.sounds) { auto pcm = decodeSound(s); Bytes pb((uint8_t*)pcm.data(), (uint8_t*)pcm.data() + pcm.size() * 2);
                printf(" s %d %u %u %d %d %d %s", s.i, s.base, s.len, s.samples, s.tune, s.cents, crc32hex(pb).c_str()); if (s.loop) printf(" loop %u %u", s.loop->start, s.loop->end); printf("\n"); }
        }
        for (auto& e : effects()) { printf("fx %d %u %d simple %d", e.i, e.slot, e.rom, (int)e.simple); if (e.simple) printf(" %d %d %d %d %d", e.sound, e.pan, e.vol, e.note, e.dur); printf(" ["); for (int s : e.sounds) printf("%d,", s); printf("]\n"); }
        // encoder on three real sounds and a synthetic tone
        auto& B = soundBank("fx");
        for (int i : {0, 8, 40}) { auto pcm = decodeSound(B.sounds[i]); auto E = adpcmEncode(pcm); Bytes bk((uint8_t*)E.book.data(), (uint8_t*)E.book.data() + E.book.size() * 2); printf("enc %d %s %s\n", i, crc32hex(E.data).c_str(), crc32hex(bk).c_str()); }
        std::vector<int16_t> x(5000); for (int n = 0; n < 5000; n++) x[n] = (int16_t)jsRound(12000 * std::sin(2 * M_PI * 440 * n / 22050.0) * std::exp(-n / 3000.0));
        auto E = adpcmEncode(x); printf("enc tone %s\n", crc32hex(E.data).c_str());
        SoundEdits ed; TuneCents t = tuneFor(22050);
        SoundEdit se; se.tune = t.tune; se.cents = t.cents; se.rep = Replacement{E.data, E.book, 4, E.samples, 22050, "tone"}; se.loopSet = true; Loop lp; lp.start = 100; lp.end = 4000; se.loop = lp; ed.banks["fx"][5] = se;
        SoundEdit s2; s2.tune = -10; s2.cents = 12; ed.banks["fx"][9] = s2;
        SoundEdit s5; s5.rep = Replacement{E.data, E.book, 4, E.samples, 16000, "tone16"}; s5.loopSet = true; ed.banks["fx"][12] = s5;
        SoundEdit s3; s3.loopSet = true; ed.banks["mus"][3] = s3;   // loop removed? (null loop on a sound without one)
        SoundEdit s4; s4.loopSet = true; Loop l4; l4.start = 50; l4.end = 900; s4.loop = l4; ed.banks["mus"][2] = s4;
        std::map<int, EffectChange> fx; EffectChange c1; c1.sound = 117; c1.vol = 100; c1.dur = 300; fx[1] = c1; EffectChange c2; c2.note = 50; c2.pan = 20; fx[7] = c2;
        auto P = soundPatch(ed, fx); for (auto& s : P.sound) printf("%s\n", s.c_str()); for (auto& s : P.rom) printf("%s\n", s.c_str());
    }
    return 0;
}
