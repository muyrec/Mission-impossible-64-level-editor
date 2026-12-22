// Sound banks, the game's ADPCM codec, effect scripts and sound edits (MI64PATCH 3).
// Bank layout ("N64 PtrTablesV2"): 0x20 count, 0x24 -> tuning bytes (semitones + 48), 0x28 -> words (first byte: cents),
// 0x2C -> wave entry offsets. Wave: sample offset in the raw file, byte length, type, flags, loop offset, codebook offset.
#include "core.h"
#include <algorithm>
#include <cmath>
#include <stdexcept>

namespace mi64 {

const double SND_OUT = 22047, SND_TPS = 96;
static const uint32_t SND_ARC = 0x94440, SND_END = 0xC00000, FX_TABLE = 0x8008BC94;
static const int FX_COUNT = 170;
struct BankDef { const char* id; int k, raw; const char* name; };
static const BankDef SBANK[2] = {{"fx", 1, 0, "Sounds"}, {"mus", 3, 2, "Music instruments"}};
static std::map<std::string, std::unique_ptr<SoundBank>> g_banks;
static std::unique_ptr<std::vector<Effect>> g_fx;
void clearSoundCaches() { g_banks.clear(); g_fx.reset(); }
static uint32_t vram2rom(uint32_t a) { return a - 0x80000400 + 0x1000; }

const SoundBank& soundBank(const std::string& id) {
    auto f = g_banks.find(id); if (f != g_banks.end()) return *f->second;
    const BankDef* B = nullptr; for (auto& b : SBANK) if (id == b.id) B = &b;
    if (!B) throw std::runtime_error("No sound bank " + id);
    auto R = std::make_unique<SoundBank>(); R->id = id; R->name = B->name;
    const Bytes* ctl = file(SND_ARC, B->k); const Archive& A = archive(SND_ARC);
    R->ctl = ctl; R->tbl = SND_ARC + A.ents[B->raw].o; R->tblLen = A.ents[B->raw].us;
    const uint8_t* c = ctl->data();
    R->n = u32(c, 0x20); R->oa = u32(c, 0x24); R->ob = u32(c, 0x28); R->oc = u32(c, 0x2C);
    for (int i = 0; i < R->n; i++) {
        Sound s; s.i = i; s.bank = id; s.w = u32(c, R->oc + 4 * i);
        uint32_t lp = u32(c, s.w + 12), bk = u32(c, s.w + 16); s.len = u32(c, s.w + 4); s.base = u32(c, s.w);
        s.order = u32(c, bk); s.npred = u32(c, bk + 4);
        for (int j = 0; j < s.order * s.npred * 8; j++) s.book.push_back((int16_t)s16(c, bk + 8 + 2 * j));
        s.samples = (int)(s.len / 9) * 16;
        s.tune = (int8_t)(uint8_t)(c[R->oa + i] - 48); s.cents = (int8_t)c[R->ob + 4 * i];
        if (lp) { Loop L; L.start = u32(c, lp); L.end = u32(c, lp + 4); L.count = u32(c, lp + 8); for (int j = 0; j < 16; j++) L.state[j] = (int16_t)s16(c, lp + 12 + 2 * j); L.hasState = true; s.loop = L; }
        R->sounds.push_back(std::move(s));
    }
    const SoundBank& r = *R; g_banks[id] = std::move(R); return r;
}
double soundRate(int tune, int cents, int note) { return SND_OUT * std::pow(2.0, (note + tune + cents / 100.0) / 12); }
TuneCents tuneFor(double rate) {
    double t = 12 * std::log2(rate / SND_OUT) - 48; int semis = (int)jsRound(t), cents = (int)jsRound((t - semis) * 100);
    if (cents > 50) { semis++; cents -= 100; } if (cents < -50) { semis--; cents += 100; }
    return {std::max(-128, std::min(127, semis)), cents};
}
static const uint8_t* soundData(const Sound& s) { const SoundBank& B = soundBank(s.bank); return rom().data() + B.tbl + s.base; }

std::vector<int16_t> adpcmDecode(const uint8_t* data, size_t n, int order, int npred, const std::vector<int16_t>& book) {
    size_t frames = n / 9; std::vector<int16_t> out(frames * 16);
    int h[8] = {0}, ins[8], o[8]; size_t p = 0;
    for (size_t f = 0; f < frames; f++) {
        int hdr = data[f * 9], sc = 1 << (hdr >> 4), pi = hdr & 15; if (pi >= npred) pi = 0;
        int b0 = pi * order * 8, last = b0 + (order - 1) * 8;
        for (int half = 0; half < 2; half++) {
            for (int j = 0; j < 8; j++) { int by = data[f * 9 + 1 + half * 4 + (j >> 1)]; int v = (j & 1) ? by & 15 : by >> 4; if (v >= 8) v -= 16; ins[j] = v * sc; }
            for (int j = 0; j < 8; j++) {
                double acc = (double)ins[j] * 2048;
                for (int q = 0; q < order; q++) acc += (double)book[b0 + q * 8 + j] * h[8 - order + q];
                for (int k = 0; k < j; k++) acc += (double)book[last + (j - k - 1)] * ins[k];
                double v = std::floor(acc / 2048); o[j] = v < -32768 ? -32768 : v > 32767 ? 32767 : (int)v;
            }
            for (int j = 0; j < 8; j++) { h[j] = o[j]; out[p++] = (int16_t)o[j]; }
        }
    }
    return out;
}
std::vector<int16_t> decodeSound(const Sound& s) { return adpcmDecode(soundData(s), s.len, s.order, s.npred, s.book); }

// --- encoder: 4 order-2 predictors fitted by least squares, then each frame takes its best predictor and scale.
typedef std::array<double, 6> F6;
typedef std::array<double, 2> C2;
static C2 solve2(const F6& S) {
    double lam = 1e-4 * (S[0] + S[2]) + 1, a = S[0] + lam, b = S[1], c = S[2] + lam, det = a * c - b * b;
    if (!(det > 0)) return {0, 0};
    double c1 = (S[3] * c - S[4] * b) / det, c2 = (S[4] * a - S[3] * b) / det;
    if (c2 > 0.98) c2 = 0.98; if (c2 < -0.98) c2 = -0.98;
    double lim = 0.995 * (1 - c2); if (c1 > lim) c1 = lim; if (c1 < -lim) c1 = -lim;
    return {c1, c2};
}
static double frameErr(const F6& F, const C2& c) { return F[5] - 2 * (c[0] * F[3] + c[1] * F[4]) + c[0] * c[0] * F[0] + 2 * c[0] * c[1] * F[1] + c[1] * c[1] * F[2]; }
static std::vector<int16_t> designBook(const std::vector<int16_t>& pcm, int npred) {
    int nf = (int)((pcm.size() + 15) / 16); std::vector<F6> F;
    auto x = [&](long i) -> double { return i >= 0 && i < (long)pcm.size() ? pcm[i] : 0; };
    for (int f = 0; f < nf; f++) {
        F6 S{0, 0, 0, 0, 0, 0};
        for (long n = f * 16; n < f * 16 + 16; n++) { double y = x(n), a = x(n - 1), b = x(n - 2); S[0] += a * a; S[1] += a * b; S[2] += b * b; S[3] += y * a; S[4] += y * b; S[5] += y * y; }
        if (S[5] > 0) F.push_back(S);
    }
    auto sum = [](const std::vector<const F6*>& list) { F6 S{0, 0, 0, 0, 0, 0}; for (auto* f : list) for (int k = 0; k < 6; k++) S[k] += (*f)[k]; return S; };
    std::vector<const F6*> all; for (auto& f : F) all.push_back(&f);
    std::vector<C2> preds{solve2(sum(all))};
    if (F.empty()) preds = {{0, 0}};
    while ((int)preds.size() < npred) {
        std::vector<C2> nx; for (auto& c : preds) { nx.push_back(c); nx.push_back({c[0] * 0.9 + 0.05, c[1] * 0.9 - 0.05}); }
        if ((int)nx.size() > npred) nx.resize(npred);
        preds = nx;
        for (int it = 0; it < 12 && !F.empty(); it++) {
            std::vector<std::vector<const F6*>> groups(preds.size());
            for (auto& f : F) { int bi = 0; double be = INFINITY; for (size_t k = 0; k < preds.size(); k++) { double e = frameErr(f, preds[k]); if (e < be) { be = e; bi = (int)k; } } groups[bi].push_back(&f); }
            std::vector<C2> np;
            for (size_t k = 0; k < groups.size(); k++) {
                if (!groups[k].empty()) { np.push_back(solve2(sum(groups[k]))); continue; }
                // empty group: restart it from the frame the current predictors handle worst
                const F6* wf = &F[0]; double we = -1;
                for (auto& f : F) { double e = INFINITY; for (auto& c : preds) e = std::min(e, frameErr(f, c)); if (e > we) { we = e; wf = &f; } }
                np.push_back(solve2(*wf));
            }
            preds = np;
        }
    }
    while ((int)preds.size() < npred) preds.push_back({0, 0});
    std::vector<int16_t> book(npred * 16);
    for (int p = 0; p < npred; p++) {
        double c1 = preds[p][0], c2 = preds[p][1];
        const int init[2][3] = {{0, 1, 0}, {1, 0, 1}};
        for (auto& in : init) {
            double a = in[1], b = in[2];
            for (int i = 0; i < 8; i++) { double y = c1 * b + c2 * a; book[p * 16 + in[0] * 8 + i] = (int16_t)clamp16(y * 2048); a = b; b = y; }
        }
    }
    return book;
}
Encoded adpcmEncode(const std::vector<int16_t>& pcm, int npred) {
    Encoded E; E.npred = npred; E.book = designBook(pcm, npred);
    const auto& book = E.book; int frames = std::max<int>(1, (int)((pcm.size() + 15) / 16));
    E.data.assign((size_t)frames * 9, 0); E.samples = frames * 16;
    int h[8] = {0}, xs[16], nibs[16], bestN[16], outs[16], bestO[16], ins[8];
    auto sim = [&](int p, int s) {
        int b0 = p * 16, sc = 1 << s; double err = 0; int h6 = h[6], h7 = h[7];
        for (int half = 0; half < 2; half++) {
            for (int j = 0; j < 8; j++) {
                double acc = (double)book[b0 + j] * h6 + (double)book[b0 + 8 + j] * h7;
                for (int k = 0; k < j; k++) acc += (double)book[b0 + 8 + (j - k - 1)] * ins[k];
                double nb = jsRound(((double)xs[half * 8 + j] * 2048 - acc) / 2048 / sc); nb = nb < -8 ? -8 : nb > 7 ? 7 : nb;
                ins[j] = (int)nb * sc;
                double v = std::floor((acc + (double)ins[j] * 2048) / 2048); v = v < -32768 ? -32768 : v > 32767 ? 32767 : v;
                nibs[half * 8 + j] = (int)nb; outs[half * 8 + j] = (int)v; double d = v - xs[half * 8 + j]; err += d * d;
            }
            h6 = outs[half * 8 + 6]; h7 = outs[half * 8 + 7];
        }
        return err;
    };
    for (int f = 0; f < frames; f++) {
        for (int j = 0; j < 16; j++) { size_t n = (size_t)f * 16 + j; xs[j] = n < pcm.size() ? pcm[n] : 0; }
        double best = INFINITY; int bp = 0, bs = 0;
        for (int p = 0; p < npred; p++) {
            // one-step prediction error with perfect history picks the scales worth trying
            double mx = 0; double a = h[6], b = h[7];
            for (int j = 0; j < 16; j++) { double e = std::fabs(xs[j] - ((double)book[p * 16 + 8] * b + (double)book[p * 16] * a) / 2048); if (e > mx) mx = e; a = b; b = xs[j]; }
            int s0 = 0; while (s0 < 12 && mx > 7 * (1 << s0)) s0++;
            for (int s = std::max(0, s0 - 2); s <= std::min(12, s0 + 1); s++) {
                double e = sim(p, s);
                if (e < best) { best = e; bp = p; bs = s; memcpy(bestN, nibs, sizeof nibs); memcpy(bestO, outs, sizeof outs); }
            }
        }
        E.data[f * 9] = (uint8_t)((bs << 4) | bp);
        for (int j = 0; j < 8; j++) E.data[f * 9 + 1 + j] = (uint8_t)(((bestN[2 * j] & 15) << 4) | (bestN[2 * j + 1] & 15));
        for (int j = 0; j < 8; j++) h[j] = bestO[8 + j];
    }
    return E;
}
void loopState(const std::vector<int16_t>& pcm, uint32_t start, int16_t out[16]) {
    size_t a = (start / 16) * 16; for (int j = 0; j < 16; j++) out[j] = a + j < pcm.size() ? pcm[a + j] : 0;
}

// --- effects
const std::vector<Effect>& effects() {
    if (g_fx) return *g_fx;
    g_fx.reset(new std::vector<Effect>);
    const Bytes& R = rom(); uint32_t tab = vram2rom(FX_TABLE);
    std::vector<uint32_t> ptrs; for (int i = 0; i < FX_COUNT; i++) ptrs.push_back(u32(R.data(), tab + 4 * i));
    std::vector<uint32_t> sorted(ptrs); std::sort(sorted.begin(), sorted.end()); sorted.erase(std::unique(sorted.begin(), sorted.end()), sorted.end());
    for (int i = 0; i < FX_COUNT; i++) {
        uint32_t addr = ptrs[i], nxt = FX_TABLE;
        for (uint32_t a : sorted) if (a > addr) { nxt = a; break; }
        Effect e; e.i = i; e.addr = addr; e.slot = nxt - addr; e.rom = vram2rom(addr);
        const uint8_t* b = R.data() + e.rom; uint32_t slot = e.slot; size_t j = 0;
        auto B = [&](size_t k) -> int { return k < slot ? b[k] : 0; };
        auto num = [&]() { int v = B(j++); if (v & 0x80) v = ((v & 0x7F) << 8) | B(j++); return v; };
        if (B(0) == 0x81) {
            j = 1; int sound = num();
            if (B(j) == 0x84 && B(j + 8) == 0x9C && B(j + 10) == 0xA6 && B(j + 12) < 0x80) {
                uint8_t env[7]; for (int k = 0; k < 7; k++) env[k] = (uint8_t)B(j + 1 + k);
                int pan = B(j + 9), vol = B(j + 11); j += 12;
                int note = B(j++), dur = num();
                if (B(j) == 0x80 && j < slot) { e.simple = true; e.sound = sound; memcpy(e.env, env, 7); e.pan = pan; e.vol = vol; e.note = note; e.dur = dur; e.sounds = {sound}; }
            }
        }
        if (!e.simple) {   // walk the commands just far enough to list the sounds used
            j = 0;
            while (j < slot) {
                int c = B(j++);
                if (c < 0x80) { num(); continue; }
                if (c == 0x80) break;
                if (c == 0x81) { int v = num(); if (v < 1024 && std::find(e.sounds.begin(), e.sounds.end(), v) == e.sounds.end()) e.sounds.push_back(v); continue; }
                if (c == 0xA7) { num(); continue; }
                int L = c == 0x84 ? 7 : (c == 0x9C || c == 0xA6 || c == 0xA8 || c == 0xA9) ? 1 : -1;
                if (L < 0) break; j += L;
            }
        }
        g_fx->push_back(e);
    }
    return *g_fx;
}
Bytes effectBytes(const Effect& e, const EffectChange& ch) {
    int sound = ch.sound.value_or(e.sound), note = ch.note.value_or(e.note), vol = ch.vol.value_or(e.vol), pan = ch.pan.value_or(e.pan), dur = std::min(0x7FFF, ch.dur.value_or(e.dur));
    Bytes b{0x81};
    auto n = [&](int x) { if (x < 128) b.push_back((uint8_t)x); else { b.push_back((uint8_t)(0x80 | (x >> 8))); b.push_back((uint8_t)(x & 255)); } };
    n(sound); b.push_back(0x84); for (int k = 0; k < 7; k++) b.push_back(e.env[k]);
    b.push_back(0x9C); b.push_back((uint8_t)(pan & 255)); b.push_back(0xA6); b.push_back((uint8_t)(vol & 127)); b.push_back((uint8_t)(note & 127)); n(dur); b.push_back(0x80);
    if (b.size() > e.slot) throw std::runtime_error("Effect " + std::to_string(e.i) + " doesn't have room for that change.");
    b.resize(e.slot, 0); return b;
}

SoundPatch soundPatch(const SoundEdits& ed, const std::map<int, EffectChange>& fx) {
    SoundPatch P; uint32_t at = SND_END;
    auto romOut = [&](uint32_t off, const Bytes& b) { for (size_t o = 0; o < b.size(); o += 1024) { char h[24]; snprintf(h, sizeof h, "%x", (unsigned)(off + o)); P.rom.push_back(std::string("rom ") + h + " " + hexOf(b.data(), o, std::min<size_t>(1024, b.size() - o))); } };
    for (auto& SB : SBANK) {
        auto Ei = ed.banks.find(SB.id); if (Ei == ed.banks.end() || Ei->second.empty()) continue;
        const SoundBank& B = soundBank(SB.id); const Bytes& ctl = *B.ctl;
        size_t size = (ctl.size() + 15) & ~(size_t)15;
        Bytes nb = ctl; std::vector<std::pair<size_t, Bytes>> parts; std::vector<std::pair<int, size_t>> waves;
        for (auto& kv : Ei->second) {
            int k = kv.first; const SoundEdit& e = kv.second; if (k < 0 || k >= B.n) continue; const Sound& sd = B.sounds[k];
            // a new sample plays at its own rate unless the pitch was changed
            std::optional<int> tt = e.tune, cc = e.cents;
            if (e.rep) { TuneCents d = tuneFor(e.rep->rate); if (!tt) tt = d.tune; if (!cc) cc = d.cents; }
            if (tt) nb[B.oa + k] = (uint8_t)((*tt + 48) & 255);
            if (cc) nb[B.ob + 4 * k] = (uint8_t)(*cc & 255);
            if (!e.rep && !e.loopSet) continue;
            Bytes data; std::vector<int16_t> book; int npred; uint32_t base; std::vector<int16_t> pcm; bool havePcm = false;
            if (e.rep) {
                data = e.rep->data; book = e.rep->book; npred = e.rep->npred;
                base = at - B.tbl; Bytes pad((data.size() + 15) & ~(size_t)15, 0); std::copy(data.begin(), data.end(), pad.begin()); romOut(at, pad); at += (uint32_t)pad.size();
                pcm = adpcmDecode(data.data(), data.size(), 2, npred, book); havePcm = true;
            } else { const uint8_t* d = soundData(sd); data.assign(d, d + sd.len); book = sd.book; npred = sd.npred; base = sd.base; }
            std::optional<Loop> loop = e.loopSet ? e.loop : sd.loop;
            if (loop && !loop->hasState) {
                if (!havePcm) { pcm = adpcmDecode(data.data(), data.size(), 2, npred, book); havePcm = true; }
                Loop L; L.start = loop->start; L.end = loop->end; L.count = 0xFFFFFFFF; loopState(pcm, L.start, L.state); L.hasState = true; loop = L;
            }
            size_t w = size, bk = w + 0x20, lp = bk + 8 + book.size() * 2, end = loop ? lp + 48 : lp;
            Bytes blk(end - w, 0);
            put32(blk.data(), 0, base); put32(blk.data(), 4, (uint32_t)data.size()); put32(blk.data(), 12, loop ? (uint32_t)lp : 0); put32(blk.data(), 16, (uint32_t)bk);
            put32(blk.data(), bk - w, 2); put32(blk.data(), bk - w + 4, npred); for (size_t j = 0; j < book.size(); j++) put16(blk.data(), bk - w + 8 + 2 * j, book[j]);
            if (loop) { put32(blk.data(), lp - w, loop->start); put32(blk.data(), lp - w + 4, loop->end); put32(blk.data(), lp - w + 8, loop->count); for (int j = 0; j < 16; j++) put16(blk.data(), lp - w + 12 + 2 * j, loop->state[j]); }
            parts.push_back({w, blk}); waves.push_back({k, w}); size = (end + 15) & ~(size_t)15;
        }
        Bytes full(size, 0); std::copy(nb.begin(), nb.end(), full.begin());
        for (auto& p : parts) std::copy(p.second.begin(), p.second.end(), full.begin() + p.first);
        for (auto& wv : waves) put32(full.data(), B.oc + 4 * wv.first, (uint32_t)wv.second);
        const Bytes& out = full.size() == ctl.size() && parts.empty() ? nb : full;
        if (out.size() == ctl.size() && std::equal(out.begin(), out.end(), ctl.begin())) continue;
        P.sound.push_back("sound " + std::to_string(ctl.size()) + " " + crc32hex(ctl) + " " + std::to_string(out.size()));
        for (size_t o = 0; o < out.size(); o += 1024) { char h[24]; snprintf(h, sizeof h, "%zx", o); P.sound.push_back(std::string("set ") + h + " " + hexOf(out.data(), o, std::min<size_t>(1024, out.size() - o))); }
    }
    const auto& FX = effects(); const Bytes& R = rom();
    for (auto& kv : fx) {
        if (kv.first < 0 || kv.first >= (int)FX.size()) continue; const Effect& e = FX[kv.first]; if (!e.simple) continue;
        Bytes b = effectBytes(e, kv.second);
        if (!std::equal(b.begin(), b.end(), R.begin() + e.rom)) romOut(e.rom, b);
    }
    return P;
}

}  // namespace mi64
