// Edits files (MI64PATCH): the same lines the web editor writes for the same edits.
#include "core.h"
#include <algorithm>
#include <cmath>

namespace mi64 {

static void wholeFile(std::vector<std::string>& out, const Bytes& orig, const Bytes& nb) {
    out.push_back(nb.size() != orig.size() ? "grow " + std::to_string(orig.size()) + " " + crc32hex(orig) + " " + std::to_string(nb.size())
                                          : "file " + std::to_string(orig.size()) + " " + crc32hex(orig));
    for (size_t o = 0; o < nb.size(); o += 1024) { char h[24]; snprintf(h, sizeof h, "%zx", o); out.push_back(std::string("set ") + h + " " + hexOf(nb.data(), o, std::min<size_t>(1024, nb.size() - o))); }
}
static void emitFile(std::vector<std::string>& grow, std::vector<std::string>& out, const Bytes* orig, const Bytes& nb) {
    if (!orig) return;
    if (nb.size() != orig->size()) { wholeFile(grow, *orig, nb); return; }
    std::vector<std::string> sets;
    for (size_t i = 0; i < nb.size();) {
        if (nb[i] == (*orig)[i]) { i++; continue; }
        size_t last = i;
        for (size_t j = i; j < nb.size() && j - last <= 8; j++) if (nb[j] != (*orig)[j]) last = j;
        for (size_t o = i; o <= last; o += 1024) { char h[24]; snprintf(h, sizeof h, "%zx", o); sets.push_back(std::string("set ") + h + " " + hexOf(nb.data(), o, std::min<size_t>(1024, last + 1 - o))); }
        i = last + 1;
    }
    if (!sets.empty()) { out.push_back("file " + std::to_string(orig->size()) + " " + crc32hex(*orig)); out.insert(out.end(), sets.begin(), sets.end()); }
}
// a resized file: the game copies the old bytes into the new buffer, so only the differences and the new part are listed
static void growDiff(std::vector<std::string>& grow, const Bytes& orig, const Bytes& nb) {
    grow.push_back("grow " + std::to_string(orig.size()) + " " + crc32hex(orig) + " " + std::to_string(nb.size()));
    for (size_t i = 0; i < nb.size();) {
        if (i < orig.size() && nb[i] == orig[i]) { i++; continue; }
        size_t last = i;
        for (size_t j = i; j < nb.size() && j - last <= 8; j++) if (j >= orig.size() || nb[j] != orig[j]) last = j;
        for (size_t o = i; o <= last; o += 1024) { char h[24]; snprintf(h, sizeof h, "%zx", o); grow.push_back(std::string("set ") + h + " " + hexOf(nb.data(), o, std::min<size_t>(1024, last + 1 - o))); }
        i = last + 1;
    }
}
/** Patch lines for one map's scenery edits. */
PatchLines mapPatch(int m, const SceneryEdits& E) {
    PatchLines P; const Bytes* b = file(ARC_MAPS, m); if (!b) return P;
    EditedMap em = editedMap(m, E); if (em.b.empty()) return P;
    if (em.b.size() != b->size()) growDiff(P.grow, *b, em.b); else emitFile(P.grow, P.file, b, em.b);
    return P;
}
static Bytes ascii(const std::string& t) { std::string c = cleanText(t); return Bytes(c.begin(), c.end()); }

/** Offsets (inside a script record) where the script can start running: its entry points. */
static std::vector<int> entries(const Bytes& rec) {
    std::vector<int> out; if (rec.size() < 2) return out;
    int h = u16(rec.data(), 0), n = h >= 16 && rec.size() >= 16 ? u16(rec.data(), 14) : 0;
    std::vector<int> raw;
    if (h >= 4 && rec.size() >= 4) raw.push_back(u16(rec.data(), 2));
    for (int i = 0; i < n && 16 + 2 * i + 2 <= h && 16 + 2 * i + 2 <= (int)rec.size(); i++) raw.push_back(u16(rec.data(), 16 + 2 * i));
    for (int o : raw) if (std::find(out.begin(), out.end(), o) == out.end()) out.push_back(o);
    std::vector<int> f; for (int o : out) if (o >= h && o < (int)rec.size()) f.push_back(o);
    return f;
}
static int OPLEN(int op) { if (op == 3 || op == 4 || op == 5 || op == 6 || op == 7 || op == 9) return 3; if (op == 8 || op == 10 || op == 14) return 5; return 1; }
static bool isBin(int op) { return (op >= 0x15 && op <= 0x21) || (op >= 0x23 && op <= 0x26); }

/** A script copied for a new object: its own number and its spawn placement are changed. */
static Bytes cloneScript(const Bytes& rec, int from, int idx, std::optional<int> spawn, int place) {
    Bytes r = rec; if (rec.size() < 2) return r;
    size_t h = std::min<size_t>(u16(r.data(), 0), r.size());
    const uint8_t* s = rec.data() + h; size_t n = rec.size() - h;
    auto isPush = [](uint8_t c) { return c == 0x05 || c == 0x09; };
    auto selfAt = [&](size_t i) { return i + 8 <= n && isPush(s[i]) && s[i + 3] == 0x09 && s[i + 6] == 0x28 && s[i + 7] == 0x3B; };
    for (size_t i = 0; i + 8 <= n;) {
        if (selfAt(i)) { if (le16s(s, i + 1) == from) { r[h + i + 1] = idx & 255; r[h + i + 2] = (idx >> 8) & 255; break; } i += 8; }
        else i++;
    }
    // shared guard code compares the script's own number (in its "self" variable) with constants: keep those tests true for the copy
    size_t sm = 0; bool found = false; for (size_t i = 0; i + 8 <= n; i++) if (selfAt(i)) { sm = i; found = true; break; }
    if (found && le16s(s, sm + 1) == from) {
        int selfVar = le16u(s, sm + 4);
        // sweep the record's code like the game's interpreter
        int H = u16(rec.data(), 0);
        std::vector<std::pair<int, int>> ins;
        if (H >= 16 && H <= (int)rec.size()) {
            int start = u16(rec.data(), 2), end = std::min<int>(u16(rec.data(), 12), (int)rec.size()); bool ok = true;
            std::vector<std::pair<int, int>> tmp;
            for (int a = start; a < end;) { int op = a < (int)rec.size() ? rec[a] : 0; if (op >= 0x5F) { ok = false; break; } tmp.push_back({a, op}); a += OPLEN(op); }
            if (ok) ins = tmp;
        }
        struct E { bool hasV = false; int v = 0, off = -1; bool hasSv = false; int sv = 0; };
        std::vector<E> st;
        auto pop = [&]() { if (st.empty()) return E(); E e = st.back(); st.pop_back(); return e; };
        auto at = [&](int i) -> int { return i >= 0 && i < (int)rec.size() ? rec[i] : 0; };
        for (auto& I : ins) {
            int op = I.second, a = I.first;
            if (op == 5 || op == 6 || op == 9) { E e; e.hasV = true; e.v = (int16_t)(uint16_t)(at(a + 1) | at(a + 2) << 8); e.off = a + 1; st.push_back(e); }
            else if (op == 7) { E e; e.hasSv = true; e.sv = at(a + 1) | at(a + 2) << 8; st.push_back(e); }
            else if (op == 0x15 || op == 0x16) {
                E b = pop(), x = pop();
                const E* pairs[2][2] = {{&x, &b}, {&b, &x}};
                for (auto& pr : pairs) if (pr[0]->hasV && pr[0]->v == from && pr[1]->hasSv && pr[1]->sv == selfVar) { r[pr[0]->off] = idx & 255; r[pr[0]->off + 1] = (idx >> 8) & 255; }
                st.push_back(E());
            } else if ((op >= 0x3C && op <= 0x4A) || (op >= 0x50 && op <= 0x5E)) {
                int k = op - (op < 0x50 ? 0x3C : 0x50); st.resize(std::max(0, (int)st.size() - k - 1)); if (op >= 0x50) st.push_back(E());
            } else if (isBin(op) || (op >= 0x29 && op <= 0x2F) || op == 0x28) { pop(); pop(); st.push_back(E()); }
            else if (op == 0x14 || op == 0x22) { pop(); st.push_back(E()); }
            else if (op == 0x3B || op == 0x37 || op == 3) pop();
            else if (op == 0 || op == 1 || op == 2 || op == 4 || op == 0x32 || op == 0x39 || op == 0x3A) st.clear();
        }
    }
    if (spawn) {
        for (size_t i = 0; i + 3 <= n;) {
            bool m = isPush(s[i]) && ((i + 10 <= n && s[i + 3] == 0x07 && s[i + 6] == 0x05 && s[i + 7] == 0x67 && s[i + 8] == 0x00 && s[i + 9] == 0x3E) ||
                                      (i + 8 <= n && s[i + 3] == 0x09 && s[i + 6] == 0x28 && s[i + 7] == 0x3B));
            if (m) { if (le16s(s, i + 1) == *spawn) { r[h + i + 1] = place & 255; r[h + i + 2] = (place >> 8) & 255; } i += 3; }
            else i++;
        }
    }
    return r;
}

PatchLines levelPatch(const Level& lvl, const LevelEdits& st) {
    PatchLines P; uint32_t a = lvl.packOff;
    const Bytes *f1o = file(a, 1), *f3o = file(a, 3), *f7o = file(a, 7), *f8o = file(a, 8);
    if (!f1o || !f3o) return P;
    uint32_t n0 = u32(f3o->data(), 0), off = u32(f3o->data(), 4);
    auto enc = [](Bytes& b, size_t o, int x, int y, int z, int rx, double ry, int rz) {
        put16(b.data(), o + 2, clamp16(x)); put16(b.data(), o + 4, clamp16(y)); put16(b.data(), o + 6, clamp16(z));
        put16(b.data(), o + 8, clamp16(rx)); double r = std::fmod(jsRound(ry), 360.0); r = std::fmod(r + 360, 360.0); put16(b.data(), o + 10, (int)r); put16(b.data(), o + 12, clamp16(rz));
    };
    // placements (file 3)
    Bytes nb3;
    if (!st.added.empty()) {
        // The placement table moves to the end of the file with the new entries after it; nothing else in the file shifts.
        size_t start = (f3o->size() + 7) & ~(size_t)7, nn = n0 + st.added.size();
        nb3.assign(start + 14 * nn, 0);
        std::copy(f3o->begin(), f3o->end(), nb3.begin());
        std::copy(f3o->begin() + off, f3o->begin() + off + 14 * n0, nb3.begin() + start);
        put32(nb3.data(), 0, (uint32_t)nn); put32(nb3.data(), 4, (uint32_t)start);
        for (auto& p : st.moved) if (p.i < (int)n0) { enc(nb3, off + 14 * p.i, p.x, p.y, p.z, p.rx, p.ry, p.rz); enc(nb3, start + 14 * p.i, p.x, p.y, p.z, p.rx, p.ry, p.rz); }
        for (size_t j = 0; j < st.added.size(); j++) {
            const Added& q = st.added[j]; size_t o = start + 14 * (n0 + j);
            long t = q.place >= 0 && q.place < (int)n0 ? (long)(off + 14 * q.place) : -1;
            if (t >= 0) std::copy(f3o->begin() + t, f3o->begin() + t + 14, nb3.begin() + o);
            enc(nb3, o, q.x, q.y, q.z, t >= 0 ? s16(f3o->data(), t + 8) : 0, q.ry, t >= 0 ? s16(f3o->data(), t + 12) : 0);
        }
    } else {
        nb3 = *f3o;
        for (auto& p : st.moved) if (p.i < (int)n0) enc(nb3, off + 14 * p.i, p.x, p.y, p.z, p.rx, p.ry, p.rz);
    }
    // script numbers changed in the editor (settings and code view): same size, written in place
    Bytes f1w = *f1o; RecInfo ri = recInfo(*f1o); int c = ri.c; const auto& offs = ri.offs;
    auto putOp = [&](size_t base, int n, double v) {
        if (base + n > f1w.size()) return;
        if (n == 2) { int x = clamp16(v); f1w[base] = x & 255; f1w[base + 1] = (x >> 8) & 255; }
        else { double r = std::isnan(v) ? 0 : jsRound(v); r = std::max(-2147483648.0, std::min(2147483647.0, r)); int32_t x = (int32_t)r; for (int b = 0; b < 4; b++) f1w[base + b] = (x >> (8 * b)) & 255; }
    };
    for (auto& kv : st.ops) { int r = kv.first; if (!(r >= 0 && r < c)) continue;
        for (auto& e : kv.second) { size_t base = offs[r] + e.first; if (base + e.second.n <= offs[r + 1]) putOp(base, e.second.n, e.second.v); } }
    // dialogue (file 7): text that fits is written in place; longer text is added at the end and the scripts that
    // use that line are pointed at it (the old line stays, so anything the editor can't trace still works)
    Bytes nb7; bool have7 = f7o != nullptr; if (have7) nb7 = *f7o;
    if (have7 && !st.dlg.empty()) {
        const Dialogue& D = dialogue(lvl);
        size_t end = !f7o->empty() && f7o->back() == 0xFF ? f7o->size() - 1 : f7o->size(), at = end;
        std::vector<Bytes> extra;
        for (auto& kv : st.dlg) {
            auto f = D.byOff.find(kv.first); if (f == D.byOff.end()) continue;
            const DlgLine& L = D.lines[f->second]; Bytes b = ascii(kv.second);
            if ((int)b.size() <= L.len) { std::fill(nb7.begin() + L.off, nb7.begin() + L.off + L.len, 0); std::copy(b.begin(), b.end(), nb7.begin() + L.off); continue; }
            if (L.refs.empty() || at + b.size() + 1 > 32767) { std::fill(nb7.begin() + L.off, nb7.begin() + L.off + L.len, 0); std::copy(b.begin(), b.begin() + L.len, nb7.begin() + L.off); continue; }
            extra.push_back(b); extra.push_back(Bytes{0});
            for (auto& r : L.refs) putOp(offs[r.k] + r.off, r.n, (double)at);
            at += b.size() + 1;
        }
        if (!extra.empty()) {
            Bytes t(at + 1, 0); std::copy(nb7.begin(), nb7.begin() + end, t.begin()); size_t q = end;
            for (auto& e : extra) { std::copy(e.begin(), e.end(), t.begin() + q); q += e.size(); }
            t[at] = 0xFF; nb7 = t;
        }
    }
    // objectives (file 8): rebuilt with the same number of objectives and the same difficulty flags
    Bytes nb8; bool have8 = f8o != nullptr; if (have8) nb8 = *f8o;
    if (have8 && st.obj) {
        auto O = objectives(lvl); Bytes o;
        for (size_t i = 0; i < O.size(); i++) {
            o.push_back((uint8_t)O[i].flag);
            Bytes t = ascii(i < st.obj->size() ? (*st.obj)[i] : O[i].text); o.insert(o.end(), t.begin(), t.end()); o.push_back(0);
        }
        o.push_back(0xFF); nb8 = o;
    }
    // scripts (file 1): copies and deletes
    Bytes nb1 = f1w;
    if (!st.added.empty()) {
        int C = c + (int)st.added.size(); size_t shift = 8 * st.added.size(), body0 = 12 + 8 * c;
        std::vector<Bytes> news;
        for (size_t j = 0; j < st.added.size(); j++) {
            const Added& q = st.added[j];
            Bytes rec(f1w.begin() + offs[q.from], f1w.begin() + offs[q.from + 1]);
            news.push_back(cloneScript(rec, q.from, c + (int)j, q.place, (int)(n0 + j)));
        }
        size_t size = f1w.size() + shift; size += size & 1;
        std::vector<size_t> pos; for (auto& r : news) { pos.push_back(size); size += r.size() + (r.size() & 1); }
        nb1.assign(size, 0);
        std::copy(f1w.begin(), f1w.begin() + 12, nb1.begin()); put32(nb1.data(), 4, (uint32_t)size); put16(nb1.data(), 8, C);
        for (int k = 0; k < c; k++) put32(nb1.data(), 12 + 4 * k, (uint32_t)(offs[k] + shift));
        for (size_t j = 0; j < news.size(); j++) put32(nb1.data(), 12 + 4 * (c + j), (uint32_t)pos[j]);
        size_t t2 = 12 + 4 * C, t3 = 12 + 6 * C;
        auto cp2 = [&](size_t dst, size_t src) { nb1[dst] = f1w[src]; nb1[dst + 1] = f1w[src + 1]; };
        for (int k = 0; k < c; k++) { cp2(t2 + 2 * k, 12 + 4 * c + 2 * k); cp2(t3 + 2 * k, 12 + 6 * c + 2 * k); }
        for (size_t j = 0; j < st.added.size(); j++) { int from = st.added[j].from; cp2(t2 + 2 * (c + j), 12 + 4 * c + 2 * from); cp2(t3 + 2 * (c + j), 12 + 6 * c + 2 * from); }
        std::copy(f1w.begin() + body0, f1w.end(), nb1.begin() + body0 + shift);
        for (size_t j = 0; j < news.size(); j++) std::copy(news[j].begin(), news[j].end(), nb1.begin() + pos[j]);
        for (int k : st.deleted) {
            Bytes rec(f1w.begin() + offs[k], f1w.begin() + offs[k + 1]);
            for (int e : entries(rec)) nb1[offs[k] + shift + e] = 0x01;
        }
    } else {
        for (int k : st.deleted) {
            Bytes rec(f1w.begin() + offs[k], f1w.begin() + offs[k + 1]);
            for (int e : entries(rec)) nb1[offs[k] + e] = 0x01;   // opcode 01 stops a script where it stands
        }
    }
    emitFile(P.grow, P.file, f3o, nb3);
    emitFile(P.grow, P.file, f1o, nb1);
    if (st.boxes) {
        const Bytes* f4o = file(a, 4); Bytes nb4 = boxFile(lvl, *st.boxes);
        if (f4o && !nb4.empty()) { if (nb4.size() != f4o->size()) growDiff(P.grow, *f4o, nb4); else emitFile(P.grow, P.file, f4o, nb4); }
        const Bytes* f9o = file(a, 9); Bytes nb9 = zoneFile(lvl, *st.boxes);
        if (f9o && !nb9.empty()) { if (nb9.size() != f9o->size()) growDiff(P.grow, *f9o, nb9); else emitFile(P.grow, P.file, f9o, nb9); }
    }
    if (have7) emitFile(P.grow, P.file, f7o, nb7);
    if (have8) emitFile(P.grow, P.file, f8o, nb8);
    return P;
}

}  // namespace mi64
