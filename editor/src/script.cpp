// Level scripts (SOOL bytecode): calls, the path a script really takes, readable listings, dialogue and objectives.
#include "core.h"
#include <algorithm>

namespace mi64 {

static std::map<std::string, Dialogue> g_dlg;
static std::unique_ptr<Catalog> g_cat;
void clearScriptCaches() { g_dlg.clear(); g_cat.reset(); }

RecInfo recInfo(const Bytes& f1) {
    RecInfo r; r.c = f1.size() >= 10 ? u16(f1.data(), 8) : 0;
    for (int i = 0; i < r.c; i++) r.offs.push_back(12 + 4 * i + 4 <= (int)f1.size() ? u32(f1.data(), 12 + 4 * i) : (uint32_t)f1.size());
    r.offs.push_back((uint32_t)f1.size());
    return r;
}
static Bytes sub(const Bytes& b, uint32_t a, uint32_t e) {
    a = std::min<uint32_t>(a, b.size()); e = std::min<uint32_t>(std::max(e, a), b.size());
    return Bytes(b.begin() + a, b.begin() + e);
}
Bytes recordOf(const Level& l, int k) {
    const Bytes* f1 = file(l.packOff, 1); if (!f1) return {};
    RecInfo ri = recInfo(*f1); if (k < 0 || k >= ri.c) return {};
    return sub(*f1, ri.offs[k], ri.offs[k + 1]);
}

static int OPLEN(int op) { if (op == 3 || op == 4 || op == 5 || op == 6 || op == 7 || op == 9) return 3; if (op == 8 || op == 10 || op == 14) return 5; return 1; }
static bool isBinop(int op) { return (op >= 0x15 && op <= 0x21 && op != 0x1B + 100) || (op >= 0x23 && op <= 0x26); }
static const char* binopName(int op) {
    switch (op) { case 0x15: return "=="; case 0x16: return "!="; case 0x17: return "and"; case 0x18: return "or"; case 0x19: return "-"; case 0x1A: return "+";
    case 0x1B: return "/"; case 0x1C: return "*"; case 0x1D: return "%"; case 0x1E: return ">"; case 0x1F: return "<"; case 0x20: return ">="; case 0x21: return "<=";
    case 0x23: return "&"; case 0x24: return "|"; case 0x25: return "<<"; case 0x26: return ">>"; }
    return nullptr;
}
static const char* nativeName(int id) {
    switch (id) { case 3: return "get_x"; case 4: return "get_y"; case 5: return "get_z"; case 0x65: return "create"; case 0x66: return "set_body"; case 0x67: return "place_at";
    case 0x6A: return "set_animation"; case 0x6B: return "set_held_item"; case 0x72: return "show_line"; case 0x85: return "show_line_for"; case 0xA2: return "show_message";
    case 0x88: return "set_x"; case 0x89: return "set_y"; case 0x8A: return "set_z"; case 0xCB: return "stack_on"; }
    return nullptr;
}
static bool isText(int id) { return id == 0x72 || id == 0x85 || id == 0xA2; }
static bool isCall(int op) { return (op >= 0x3C && op <= 0x4A) || (op >= 0x50 && op <= 0x5E); }

struct Fields { int h = 0, start = 0, end = 0; std::vector<int> entries; bool ok = false; };
static Fields recFields(const Bytes& rec) {
    Fields F; F.h = rec.size() >= 2 ? u16(rec.data(), 0) : 0;
    if (F.h < 16 || F.h > (int)rec.size()) return F;
    std::vector<int> f; for (int i = 2; i + 2 <= F.h; i += 2) f.push_back(u16(rec.data(), i));
    F.start = f[0]; F.end = std::min<int>(f[5], (int)rec.size());
    for (int i = 7; i < 7 + f[6] && i < (int)f.size(); i++) F.entries.push_back(f[i]);
    F.ok = true; return F;
}
struct Ins { int a, op, n; };
static bool sweepRec(const Bytes& rec, std::vector<Ins>& out) {
    Fields H = recFields(rec); if (!H.ok) return false;
    int a = H.start;
    while (a < H.end) { int op = a < (int)rec.size() ? rec[a] : 0; if (op >= 0x5F) return false; out.push_back({a, op, OPLEN(op)}); a += OPLEN(op); }
    return true;
}
static inline uint8_t at(const Bytes& r, int i) { return i >= 0 && i < (int)r.size() ? r[i] : 0; }
static int opnd(const Bytes& rec, int a, int n) {
    if (n == 3) return (int16_t)(uint16_t)(at(rec, a + 1) | at(rec, a + 2) << 8);
    return (int32_t)((uint32_t)at(rec, a + 1) | (uint32_t)at(rec, a + 2) << 8 | (uint32_t)at(rec, a + 3) << 16 | (uint32_t)at(rec, a + 4) << 24);
}
static inline int u16le(const Bytes& r, int i) { return at(r, i) | at(r, i + 1) << 8; }

std::vector<Call> recCalls(const Bytes& rec) {
    std::vector<Ins> ins; std::vector<Call> out; if (!sweepRec(rec, ins)) return out;
    std::vector<Arg> st; Arg X;
    auto pop = [&]() { if (st.empty()) return X; Arg a = st.back(); st.pop_back(); return a; };
    for (auto& I : ins) {
        int op = I.op;
        if (op == 5 || op == 6 || op == 9 || op == 8 || op == 10) { Arg a; a.imm = true; a.known = true; a.v = opnd(rec, I.a, I.n); a.off = I.a + 1; a.n = I.n - 1; st.push_back(a); }
        else if (op == 7) { Arg a; a.varAddr = u16le(rec, I.a + 1); st.push_back(a); }
        else if (isCall(op)) {
            int n = op - (op < 0x50 ? 0x3C : 0x50); Arg id = pop(); std::vector<Arg> args;
            for (int i = 0; i < n; i++) args.insert(args.begin(), pop());
            if (id.imm) { Call c; c.a = I.a; c.id = id.v; c.args = args; out.push_back(c); }
            if (op >= 0x50) st.push_back(X);
        } else if (op == 0x28) { Arg addr = pop(), val = pop(); Call c; c.a = I.a; c.store = true; c.addr = addr; c.val = val; out.push_back(c); st.push_back(X); }
        else if (op == 0x14 || op == 0x22) { pop(); st.push_back(X); }
        else if (binopName(op) || (op >= 0x29 && op <= 0x2F)) { pop(); pop(); st.push_back(X); }
        else if (op == 0x3B || op == 0x37 || op == 3) pop();
        else if (op == 0 || op == 1 || op == 2 || op == 4 || op == 0x32 || op == 0x39 || op == 0x3A) st.clear();
    }
    return out;
}

std::map<int, Found> effective(const Bytes& rec) {
    std::map<int, Found> found;
    std::vector<Ins> ins; if (!sweepRec(rec, ins)) return found;
    Fields H = recFields(rec);
    std::unordered_map<int, int> atIdx; for (size_t i = 0; i < ins.size(); i++) atIdx[ins[i].a] = (int)i;
    std::map<int, int> vars; Arg U;
    std::vector<int> starts{H.start}; for (int e : H.entries) if (e != H.start) starts.push_back(e);
    int steps = 0;
    for (int s0 : starts) {
        auto f0 = atIdx.find(s0); int i = f0 == atIdx.end() ? -1 : f0->second;
        std::vector<Arg> st;
        auto pop = [&]() { if (st.empty()) return U; Arg a = st.back(); st.pop_back(); return a; };
        auto K = [](int v) { Arg a; a.known = true; a.v = v; return a; };
        while (i >= 0 && i < (int)ins.size() && steps++ < 6000) {
            const Ins& I = ins[i]; int op = I.op;
            if (op == 5 || op == 6 || op == 9 || op == 8 || op == 10) { Arg a = K(opnd(rec, I.a, I.n)); a.imm = true; a.off = I.a + 1; a.n = I.n - 1; st.push_back(a); }
            else if (op == 7) { int ad = u16le(rec, I.a + 1); auto v = vars.find(ad); st.push_back(v != vars.end() ? K(v->second) : U); }
            else if (op == 0x28) { Arg ad = pop(), val = pop(); if (ad.known) { if (val.known) vars[ad.v] = val.v; else vars.erase(ad.v); } st.push_back(val); }
            else if (binopName(op)) {
                Arg b = pop(), a = pop(); bool ok = a.known && b.known; long long r = 0; bool def = true;
                if (ok) { long long x = a.v, y = b.v;
                    switch (op) { case 0x15: r = x == y; break; case 0x16: r = x != y; break; case 0x17: r = x && y; break; case 0x18: r = x || y; break;
                        case 0x19: r = x - y; break; case 0x1A: r = x + y; break; case 0x1C: r = x * y; break; case 0x1E: r = x > y; break; case 0x1F: r = x < y; break;
                        case 0x20: r = x >= y; break; case 0x21: r = x <= y; break; case 0x23: r = (int)(x & y); break; case 0x24: r = (int)(x | y); break; default: def = false; } }
                st.push_back(ok && def ? K((int)r) : U);
            }
            else if (op == 0x14 || op == 0x22) { Arg a = pop(); st.push_back(a.known ? K(op == 0x14 ? !a.v : -a.v) : U); }
            else if (op == 3) { Arg c = pop(); if (!c.known) break; if (c.v == 0) { auto f = atIdx.find(u16le(rec, I.a + 1)); i = f == atIdx.end() ? -1 : f->second; continue; } }
            else if (op == 4) { auto f = atIdx.find(u16le(rec, I.a + 1)); i = f == atIdx.end() ? -1 : f->second; continue; }
            else if (isCall(op)) {
                int n = op - (op < 0x50 ? 0x3C : 0x50); Arg id = pop(); std::vector<Arg> args;
                for (int k = 0; k < n; k++) args.insert(args.begin(), pop());
                if (id.known && !found.count(id.v)) found[id.v] = {args, I.a};
                if (op >= 0x50) st.push_back(U);
            }
            else if (op == 0x3B || op == 0x37) pop();
            else if (op == 0 || op == 1 || op == 2 || op == 0x39 || op == 0x3A) break;
            else if (op >= 0x29 && op <= 0x2F) { pop(); pop(); st.push_back(U); }
            i++;
        }
    }
    return found;
}

static std::string hex2(int v) { char s[8]; snprintf(s, sizeof s, "%02x", v); return s; }
static std::string hexs(int v) { char s[8]; snprintf(s, sizeof s, "%x", v); return s; }
Listing decompile(const Bytes& rec, const Level* lvl) {
    Listing L; std::vector<Ins> ins; if (!sweepRec(rec, ins)) return L;
    Fields H = recFields(rec);
    std::set<int> labels(H.entries.begin(), H.entries.end());
    for (auto& I : ins) if (I.op == 3 || I.op == 4) labels.insert(u16le(rec, I.a + 1));
    const Dialogue* dlg = lvl ? &dialogue(*lvl) : nullptr;
    using Toks = std::vector<Tok>;
    std::vector<Toks> st;
    auto S = [](const std::string& s) { Tok t; t.t = 's'; t.s = s; return t; };
    auto V = [](int a) { Tok t; t.t = 'v'; t.s = "v" + std::to_string(a); return t; };
    auto emit = [&](int a, Toks toks, bool label = false) { Line ln; ln.a = a; ln.toks = std::move(toks); ln.label = label; L.lines.push_back(std::move(ln)); };
    auto flush = [&](int a) { for (auto& e : st) emit(a, e); st.clear(); };
    auto pop = [&]() -> Toks { if (st.empty()) return Toks{S("?")}; Toks t = st.back(); st.pop_back(); return t; };
    for (auto& I : ins) {
        if (labels.count(I.a)) { flush(I.a); emit(I.a, {}, true); }
        int op = I.op;
        if (op == 5 || op == 6 || op == 9 || op == 8 || op == 10) { Tok t; t.t = 'n'; t.v = opnd(rec, I.a, I.n); t.off = I.a + 1; t.n = I.n - 1; st.push_back({t}); }
        else if (op == 7) st.push_back({V(u16le(rec, I.a + 1))});
        else if (isCall(op)) {
            int n = op - (op < 0x50 ? 0x3C : 0x50); Toks id = pop(); std::vector<Toks> args;
            for (int i = 0; i < n; i++) args.insert(args.begin(), pop());
            const Tok* idn = id.size() == 1 && id[0].t == 'n' ? &id[0] : nullptr;
            const char* name = idn ? nativeName(idn->v) : nullptr;
            Toks call; if (name) call.push_back(S(name)); else { call.push_back(S("native ")); call.insert(call.end(), id.begin(), id.end()); }
            call.push_back(S("("));
            for (size_t i = 0; i < args.size(); i++) { if (i) call.push_back(S(", ")); call.insert(call.end(), args[i].begin(), args[i].end()); }
            call.push_back(S(")"));
            if (idn && isText(idn->v) && !args.empty()) {
                const Toks& last = args.back();
                if (last.size() == 1 && last[0].t == 'n' && dlg) { auto f = dlg->byOff.find(last[0].v); if (f != dlg->byOff.end()) { Tok c; c.t = 'c'; c.s = "\"" + dlg->lines[f->second].text + "\""; call.push_back(c); } }
            }
            if (op >= 0x50) st.push_back(call); else emit(I.a, call);
        } else if (op == 0x28) {
            Toks addr = pop(), val = pop(), target;
            if (addr.size() == 1 && addr[0].t == 'n') target = {V(addr[0].v)}; else { target.push_back(S("[")); target.insert(target.end(), addr.begin(), addr.end()); target.push_back(S("]")); }
            target.push_back(S(" = ")); target.insert(target.end(), val.begin(), val.end()); st.push_back(target);
        } else if (op == 0x14 || op == 0x22) { Toks a = pop(); Toks t{S(op == 0x14 ? "not " : "-")}; t.insert(t.end(), a.begin(), a.end()); st.push_back(t); }
        else if (binopName(op)) { Toks b = pop(), a = pop(); Toks t{S("(")}; t.insert(t.end(), a.begin(), a.end()); t.push_back(S(std::string(" ") + binopName(op) + " ")); t.insert(t.end(), b.begin(), b.end()); t.push_back(S(")")); st.push_back(t); }
        else if (op >= 0x29 && op <= 0x2F) { Toks b = pop(), a = pop(); Toks t{S("op" + hexs(op) + "(")}; t.insert(t.end(), a.begin(), a.end()); t.push_back(S(", ")); t.insert(t.end(), b.begin(), b.end()); t.push_back(S(")")); st.push_back(t); }
        else if (op == 0x3B) { if (!st.empty()) { Toks e = st.back(); st.pop_back(); emit(I.a, e); } }
        else if (op == 3) { Toks e = pop(); flush(I.a); Toks t{S("if not ")}; t.insert(t.end(), e.begin(), e.end()); t.push_back(S(" goto ")); Tok l; l.t = 'L'; l.to = u16le(rec, I.a + 1); t.push_back(l); emit(I.a, t); }
        else if (op == 4) { flush(I.a); Tok l; l.t = 'L'; l.to = u16le(rec, I.a + 1); emit(I.a, {S("goto "), l}); }
        else if (op == 0x37) { Toks e = pop(); flush(I.a); Toks t{S("wait(")}; t.insert(t.end(), e.begin(), e.end()); t.push_back(S(")")); emit(I.a, t); }
        else {
            flush(I.a);
            const char* nm = op == 0 ? "end" : op == 1 ? "halt" : op == 2 ? "return" : op == 0x32 ? "yield" : op == 0x37 ? "wait" : nullptr;
            emit(I.a, {S(nm ? nm : "op " + hex2(op))});
        }
    }
    flush(H.end);
    L.start = H.start; L.end = H.end; L.ok = true;
    return L;
}

const Dialogue& dialogue(const Level& lvl) {
    auto it = g_dlg.find(lvl.pack); if (it != g_dlg.end()) return it->second;
    Dialogue D; const Bytes* f7p = file(lvl.packOff, 7); Bytes f7 = f7p ? *f7p : Bytes(); const Bytes* f1 = file(lvl.packOff, 1);
    size_t o = 0;
    while (o < f7.size() && f7[o] != 0xFF) {
        size_t e = o; while (e < f7.size() && f7[e] != 0) e++;
        if (e > o) { DlgLine L; L.off = (int)o; L.len = (int)(e - o); L.text.assign((const char*)&f7[o], e - o); D.byOff[(int)o] = (int)D.lines.size(); D.lines.push_back(L); }
        o = e + 1;
    }
    if (f1) {
        RecInfo ri = recInfo(*f1);
        for (int r = 0; r < ri.c; r++) {
            Bytes rec = sub(*f1, ri.offs[r], ri.offs[r + 1]);
            auto calls = recCalls(rec);
            std::map<int, std::vector<Arg>> stores;
            for (auto& x : calls) if (x.store && x.addr.imm) stores[x.addr.v].push_back(x.val);
            for (auto& x : calls) {
                if (x.store || !isText(x.id) || x.args.empty()) continue;
                const Arg& arg = x.args.back();
                std::vector<Arg> srcs;
                if (arg.imm) srcs.push_back(arg);
                else if (arg.varAddr >= 0) { auto f = stores.find(arg.varAddr); if (f != stores.end()) srcs = f->second; }
                bool bad = srcs.empty(); for (auto& s : srcs) if (!s.imm) bad = true;
                if (bad) { D.loose++; continue; }
                for (auto& s : srcs) { auto f = D.byOff.find(s.v); if (f != D.byOff.end()) D.lines[f->second].refs.push_back({r, s.off, s.n}); else D.loose++; }
            }
        }
    }
    D.size = f7.size();
    return g_dlg[lvl.pack] = D;
}
std::vector<Objective> objectives(const Level& lvl) {
    std::vector<Objective> out; const Bytes* f8 = file(lvl.packOff, 8); if (!f8) return out;
    size_t i = 0;
    while (i < f8->size() && (*f8)[i] != 0xFF) {
        size_t e = i + 1; while (e < f8->size() && (*f8)[e] != 0) e++;
        out.push_back({(*f8)[i], std::string((const char*)f8->data() + std::min(i + 1, f8->size()), e > i + 1 ? e - i - 1 : 0)});
        i = e + 1;
    }
    return out;
}

std::vector<Setting> settings(const Level& lvl, int k) {
    auto f = effective(recordOf(lvl, k)); std::vector<Setting> out;
    auto add = [&](const std::string& key, int id) {
        auto x = f.find(id); if (x == f.end() || x->second.args.empty() || x->second.args[0].off < 0) return;
        out.push_back({key, x->second.args[0].v, x->second.args[0].off, x->second.args[0].n});
    };
    add("body", 0x66); add("item", 0x6B);
    auto cr = f.find(0x65);
    if (cr != f.end() && cr->second.args.size() > 1 && cr->second.args[1].known && (cr->second.args[1].v == 1 || cr->second.args[1].v == 2)) add(cr->second.args[1].v == 1 ? "object" : "pickup", 0x65);
    return out;
}
const Catalog& catalog() {
    if (g_cat) return *g_cat;
    std::map<int, CatEntry> m[3];
    for (auto& lvl : levels()) {
        const Bytes* f1 = file(lvl.packOff, 1); if (!f1) continue;
        RecInfo ri = recInfo(*f1);
        for (int r = 0; r < ri.c; r++) for (auto& x : recCalls(sub(*f1, ri.offs[r], ri.offs[r + 1]))) {
            if (x.store || x.args.empty() || !x.args[0].imm) continue;
            int key = x.id == 0x66 ? 0 : x.id == 0x6B ? 1 : x.id == 0x6A ? 2 : -1; if (key < 0) continue;
            int v = x.args[0].v;
            if (!m[key].count(v)) {
                std::string who = "script " + std::to_string(r);
                for (auto& s : lvl.scripts) if (s.n == r) { who = s.label.empty() ? "null" : s.label; break; }
                m[key][v] = {v, 0, lvl.pack, who};
            }
            m[key][v].count++;
        }
    }
    g_cat.reset(new Catalog);
    for (auto& kv : m[0]) g_cat->body.push_back(kv.second);
    for (auto& kv : m[1]) g_cat->item.push_back(kv.second);
    for (auto& kv : m[2]) g_cat->anim.push_back(kv.second);
    return *g_cat;
}

}  // namespace mi64
