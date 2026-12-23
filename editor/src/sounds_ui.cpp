// Sounds: effects (what the game plays), the sounds they use and the music instruments; play, replace, retune, loop.
#include "app.h"
#include <algorithm>
#include <cmath>
#include <sstream>
#include "imgui.h"

extern "C" int mi64_decode_audio(const unsigned char* data, size_t n, float** out, int* channels, int* rate, unsigned long long* frames);

namespace app {

SoundEdits SE;
static int sndTab = 0;   // 0 effects, 1 sounds, 2 music instruments
static std::string sStat;
static float S(float v) { return v * uiScale; }
static const char* SNDN(const std::string& id) { return id == "fx" ? "Sound" : "Instrument"; }

struct Now { const Sound* sd; const SoundEdit* e; const Replacement* rep; int tune, cents, samples; std::optional<Loop> loop; double rate; TuneCents base; };
static Now sndNow(const std::string& id, int i) {
    const Sound& sd = soundBank(id).sounds[i]; static const SoundEdit none;
    const SoundEdit* e = &none; auto b = SE.banks.find(id); if (b != SE.banks.end()) { auto f = b->second.find(i); if (f != b->second.end()) e = &f->second; }
    const Replacement* rep = e->rep ? &*e->rep : nullptr;
    Now n; n.sd = &sd; n.e = e; n.rep = rep;
    TuneCents rt = rep ? tuneFor(rep->rate) : TuneCents{sd.tune, sd.cents};
    n.tune = e->tune ? *e->tune : rt.tune; n.cents = e->cents ? *e->cents : rt.cents;
    n.samples = rep ? rep->samples : sd.samples;
    n.loop = e->loopSet ? e->loop : (rep ? std::nullopt : sd.loop);
    n.rate = soundRate(n.tune, n.cents, 48); n.base = rt;
    return n;
}
static std::map<std::string, std::vector<int16_t>> pcmCache;
static const std::vector<int16_t>& sndPcm(const std::string& id, int i, bool orig = false) {
    Now n = sndNow(id, i);
    std::string key = id + std::to_string(i) + (orig || !n.rep ? "o" : "r" + std::to_string(n.rep->samples) + "_" + std::to_string(n.rep->data.size()) + "_" + n.rep->name);
    auto f = pcmCache.find(key); if (f != pcmCache.end()) return f->second;
    if (pcmCache.size() > 64) pcmCache.clear();
    return pcmCache[key] = orig || !n.rep ? decodeSound(*n.sd) : adpcmDecode(n.rep->data.data(), n.rep->data.size(), 2, n.rep->npred, n.rep->book);
}
SndCount edCount() { SndCount c; for (auto& b : SE.banks) for (auto& kv : b.second) { if (kv.second.rep) c.r++; else c.c++; } c.f = (int)SE.effects.size(); return c; }
struct FxNow { int sound, note, vol, pan, dur; };
static FxNow fxNow(const Effect& e) {
    FxNow v{e.sound, e.note, e.vol, e.pan, e.dur}; auto f = SE.effects.find(e.i); if (f == SE.effects.end()) return v;
    const EffectChange& c = f->second; if (c.sound) v.sound = *c.sound; if (c.note) v.note = *c.note; if (c.vol) v.vol = *c.vol; if (c.pan) v.pan = *c.pan; if (c.dur) v.dur = *c.dur; return v;
}
/** Ticks an effect needs so the whole sample plays (the game cuts the sound when the note ends). */
static int fxNeed(const FxNow& v) { Now n = sndNow("fx", v.sound); if (n.loop) return 0; double r = std::min(2 * SND_OUT, soundRate(n.tune, n.cents, v.note)); return (int)std::ceil(n.samples / r * SND_TPS) + 8; }
static int fxDur(const Effect& e) {
    FxNow v = fxNow(e); auto f = SE.effects.find(e.i); EffectChange ch = f != SE.effects.end() ? f->second : EffectChange();
    if (ch.dur || v.dur >= 0x7FFF) return v.dur;
    // only effects that now play a new sample, or a different sound, grow to fit it; the game's own lengths stay
    if (!sndNow("fx", v.sound).rep && !ch.sound && !ch.note) return v.dur;
    return std::min(0x7FFE, std::max(v.dur, fxNeed(v)));
}
static std::vector<int> fxUsers(int i) {
    std::vector<int> out; for (auto& e : effects()) { if (e.simple ? fxNow(e).sound == i : std::find(e.sounds.begin(), e.sounds.end(), i) != e.sounds.end()) out.push_back(e.i); } return out;
}
SoundPatch soundPatchLines() {
    SndCount c = edCount();
    if (!c.r && !c.c && !c.f) { bool any = false; for (auto& e : effects()) if (e.simple && fxDur(e) != e.dur) any = true; if (!any) return {}; }
    std::map<int, EffectChange> fx;
    for (auto& e : effects()) {
        if (!e.simple) continue; FxNow v = fxNow(e); int d = fxDur(e);
        if (SE.effects.count(e.i) || d != e.dur) { EffectChange ch; ch.sound = v.sound; ch.note = v.note; ch.vol = v.vol; ch.pan = v.pan; ch.dur = d; fx[e.i] = ch; }
    }
    return soundPatch(SE, fx);
}

// ---------- kept between runs ----------
static std::string hexs(const std::string& s) { return hexOf((const uint8_t*)s.data(), 0, s.size()); }
static std::string unhex(const std::string& h) { std::string o; for (size_t i = 0; i + 1 < h.size(); i += 2) o += (char)strtol(h.substr(i, 2).c_str(), nullptr, 16); return o; }
static std::string opt(const std::optional<int>& v) { return v ? std::to_string(*v) : "-"; }
void saveSoundLines(std::vector<std::string>& out) {
    for (auto& b : SE.banks) for (auto& kv : b.second) {
        const SoundEdit& e = kv.second;
        std::string loop = !e.loopSet ? "keep" : !e.loop ? "none" : std::to_string(e.loop->start) + ":" + std::to_string(e.loop->end);
        std::string s = "snd " + b.first + " " + std::to_string(kv.first) + " " + opt(e.tune) + " " + opt(e.cents) + " " + loop;
        if (e.rep) {
            std::string book; for (size_t i = 0; i < e.rep->book.size(); i++) book += (i ? "," : "") + std::to_string(e.rep->book[i]);
            char r[32]; snprintf(r, sizeof r, "%.3f", e.rep->rate);
            s += std::string(" ") + r + " " + std::to_string(e.rep->npred) + " " + std::to_string(e.rep->samples) + " " + hexs(e.rep->name.empty() ? "sound" : e.rep->name) + " " + book + " " + hexOf(e.rep->data.data(), 0, e.rep->data.size());
        }
        out.push_back(s);
    }
    for (auto& kv : SE.effects) out.push_back("fx " + std::to_string(kv.first) + " " + opt(kv.second.sound) + " " + opt(kv.second.note) + " " + opt(kv.second.vol) + " " + opt(kv.second.pan) + " " + opt(kv.second.dur));
}
void loadSounds(const std::vector<std::string>& lines) {
    SE = SoundEdits(); pcmCache.clear();
    auto num = [](const std::string& t) -> std::optional<int> { if (t == "-" || t.empty()) return std::nullopt; return atoi(t.c_str()); };
    for (auto& ln : lines) {
        std::istringstream is(ln); std::string k; is >> k;
        if (k == "snd") {
            std::string bank, ts, cs, loop; int i; is >> bank >> i >> ts >> cs >> loop;
            if (bank != "fx" && bank != "mus") continue; if (i < 0 || i >= soundBank(bank).n) continue;
            SoundEdit e; e.tune = num(ts); e.cents = num(cs);
            if (loop == "none") { e.loopSet = true; } else if (loop != "keep") { size_t c = loop.find(':'); if (c != std::string::npos) { Loop L; L.start = atoi(loop.c_str()); L.end = atoi(loop.c_str() + c + 1); e.loopSet = true; e.loop = L; } }
            std::string rate; if (is >> rate) {
                Replacement r; r.rate = atof(rate.c_str()); std::string name, book, data; is >> r.npred >> r.samples >> name >> book >> data; r.name = unhex(name);
                std::stringstream bs(book); std::string t; while (std::getline(bs, t, ',')) r.book.push_back((int16_t)atoi(t.c_str()));
                for (size_t j = 0; j + 1 < data.size(); j += 2) r.data.push_back((uint8_t)strtol(data.substr(j, 2).c_str(), nullptr, 16));
                if ((int)r.book.size() == r.npred * 16 && !r.data.empty()) e.rep = r;
            }
            SE.banks[bank][i] = e;
        } else if (k == "fx") {
            int i; std::string a, b, c, d, f; is >> i >> a >> b >> c >> d >> f;
            EffectChange ch; ch.sound = num(a); ch.note = num(b); ch.vol = num(c); ch.pan = num(d); ch.dur = num(f);
            if (i >= 0 && i < (int)effects().size()) SE.effects[i] = ch;
        }
    }
}

// ---------- playback ----------
static int tagSound(const std::string& id, int i, bool orig) { return (id == "fx" ? 20000 : 30000) + i + (orig ? 5000 : 0); }
static void noAudio() { if (status == "Sound playback isn't available on this computer.") sStat = status; }
static void playSound(const std::string& id, int i, bool orig) {
    int tag = tagSound(id, i, orig); if (playingTag() == tag) { stopSound(); return; }
    Now n = sndNow(id, i); const auto& pcm = sndPcm(id, i, orig);
    double rate = orig ? soundRate(n.sd->tune, n.sd->cents, 48) : n.rate; std::optional<Loop> loop = orig ? n.sd->loop : n.loop;
    playPcm(pcm, rate, loop, 1, 0, loop ? std::max(3.0, 2.0 * loop->end / rate) : 0, tag); noAudio();
}
static void playEffect(const Effect& e) {
    int tag = 10000 + e.i; if (playingTag() == tag) { stopSound(); return; }
    if (!e.simple) { if (!e.sounds.empty() && e.sounds[0] < soundBank("fx").n) { Now n = sndNow("fx", e.sounds[0]); playPcm(sndPcm("fx", e.sounds[0]), n.rate, n.loop, 1, 0, n.loop ? 6 : 0, tag); } return; }
    FxNow v = fxNow(e); if (v.sound < 0 || v.sound >= soundBank("fx").n) return;
    Now n = sndNow("fx", v.sound); double r = std::min(2 * SND_OUT, soundRate(n.tune, n.cents, v.note)); int d = fxDur(e);
    double pan = std::max(-1.0, std::min(1.0, ((v.pan >> 1) - 64) / 64.0));
    playPcm(sndPcm("fx", v.sound), r, n.loop, v.vol / 127.0, pan == 0 ? 1e-9 : pan, d >= 0x7FFF ? (n.loop ? 6 : 0) : d / SND_TPS + 0.05, tag); noAudio();
}

// ---------- reading a sound file ----------
// Windowed-sinc resampler (Hann, 32 taps per side), mono.
static std::vector<float> resample(const std::vector<float>& x, double inRate, double outRate) {
    if (std::fabs(inRate - outRate) < 0.5) return x;
    double ratio = outRate / inRate, cut = std::min(1.0, ratio); const int Z = 32;
    size_t n = (size_t)std::floor(x.size() * ratio); std::vector<float> y(n);
    for (size_t i = 0; i < n; i++) {
        double t = i / ratio; long c = (long)std::floor(t); double acc = 0, wsum = 0;
        for (long j = c - Z + 1; j <= c + Z; j++) {
            double d = (t - j) * cut; double sinc = std::fabs(d) < 1e-9 ? 1 : std::sin(M_PI * d) / (M_PI * d);
            double win = 0.5 + 0.5 * std::cos(M_PI * (t - j) / (Z + 1)); double w = sinc * win;
            if (j >= 0 && j < (long)x.size()) acc += x[j] * w; wsum += w;
        }
        y[i] = (float)(wsum != 0 ? acc / wsum : 0);
    }
    return y;
}
static bool replaceSound(const std::string& id, int i, const std::string& path, double rate, bool match, bool& cut) {
    std::vector<uint8_t> b; if (!readFile(path, b)) { sStat = "Couldn't read that file."; return false; }
    float* data = nullptr; int ch = 0, sr = 0; unsigned long long frames = 0;
    if (!mi64_decode_audio(b.data(), b.size(), &data, &ch, &sr, &frames) || ch < 1 || sr < 1000) { sStat = "This file couldn't be read as sound. WAV, MP3, OGG and FLAC files work."; if (data) free(data); return false; }
    std::vector<float> mono(frames); for (size_t f = 0; f < frames; f++) { double s = 0; for (int c = 0; c < ch; c++) s += data[f * ch + c]; mono[f] = (float)(s / ch); }
    free(data);
    std::vector<float> pcm = resample(mono, sr, rate);
    size_t maxN = (size_t)std::round(rate * 60); cut = pcm.size() > maxN; if (cut) pcm.resize(maxN);
    float peak = 0; for (float v : pcm) peak = std::max(peak, std::fabs(v));
    if (peak < 1e-5f) { sStat = "That file is silent."; return false; }
    double gain = 32000 / peak;
    if (match) {
        double ref = 0; long k = 0; for (int16_t v : sndPcm(id, i, true)) if (std::abs(v) > 64) { ref += (double)v * v; k++; } ref = k ? std::sqrt(ref / k) : 0;
        double s = 0; long m = 0; for (float v : pcm) if (std::fabs(v) * 32768 > 64) { s += (double)v * v; m++; } double nr = m ? std::sqrt(s / m) : 0;
        if (ref > 0 && nr > 0) gain = std::min(gain, ref / nr);
    }
    std::vector<int16_t> x(pcm.size()); for (size_t j = 0; j < x.size(); j++) x[j] = (int16_t)std::max(-32768.0, std::min(32767.0, jsRound(pcm[j] * gain)));
    Encoded enc = adpcmEncode(x);
    SoundEdit e; std::string name = path; size_t sl = name.find_last_of("/\\"); if (sl != std::string::npos) name = name.substr(sl + 1);
    e.rep = Replacement{enc.data, enc.book, enc.npred, enc.samples, rate, name};
    const Sound& sd = soundBank(id).sounds[i];
    e.loopSet = true; if (sd.loop) { Loop L; L.start = 0; L.end = (uint32_t)x.size(); e.loop = L; }
    SE.banks[id][i] = e; pcmCache.clear(); saveEdits();
    return true;
}
static std::vector<uint8_t> wavBytes(const std::vector<int16_t>& pcm, int rate) {
    uint32_t n = (uint32_t)pcm.size(); std::vector<uint8_t> b(44 + 2 * (size_t)n);
    auto w32 = [&](int o, uint32_t v) { memcpy(&b[o], &v, 4); }; auto w16 = [&](int o, uint16_t v) { memcpy(&b[o], &v, 2); };
    memcpy(&b[0], "RIFF", 4); w32(4, 36 + 2 * n); memcpy(&b[8], "WAVEfmt ", 8); w32(16, 16); w16(20, 1); w16(22, 1); w32(24, rate); w32(28, rate * 2); w16(32, 2); w16(34, 16);
    memcpy(&b[36], "data", 4); w32(40, 2 * n); memcpy(&b[44], pcm.data(), 2 * (size_t)n); return b;
}

// ---------- screens ----------
static std::string secs(int n, double r) { char b[32]; double s = n / r; snprintf(b, sizeof b, s < 10 ? "%.2f s" : "%.1f s", s); return b; }
static std::string khz(double r) { char b[32]; snprintf(b, sizeof b, r < 10000 ? "%.1f kHz" : "%.0f kHz", r / 1000); return b; }
static void row(int tag, const std::function<void()>& onPlay, const std::string& name, const std::string& meta, const std::string& mark, const std::function<void()>& onOpen, const char* id) {
    ImGui::PushID(id);
    float h = S(46); ImVec2 p = ImGui::GetCursorScreenPos();
    ImGui::SetCursorScreenPos(ImVec2(p.x, p.y + (h - S(40)) / 2));
    if (PlayButton("##play", playingTag() == tag, S(40))) onPlay();
    ImGui::SameLine(0, S(6)); ImGui::SetCursorScreenPos(ImVec2(ImGui::GetCursorScreenPos().x, p.y));
    float w = ImGui::GetContentRegionAvail().x; ImVec2 q = ImGui::GetCursorScreenPos();
    if (ImGui::Selectable("##open", false, 0, ImVec2(w, h))) onOpen();
    ImGui::SetCursorScreenPos(ImVec2(q.x + S(6), q.y + (h - ImGui::GetTextLineHeight()) / 2));
    ImGui::PushFont(F.bold); ImGui::TextUnformatted(name.c_str()); ImGui::PopFont(); ImGui::SameLine(q.x - ImGui::GetWindowPos().x + S(110));
    ImGui::TextUnformatted(meta.c_str());
    if (!mark.empty()) { ImGui::SameLine(); ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(1, 0.54f, 0.17f, 1)); ImGui::TextUnformatted(mark.c_str()); ImGui::PopStyleColor(); }
    ImGui::SetCursorScreenPos(ImVec2(p.x, p.y + h + S(1)));
    ImGui::GetWindowDrawList()->AddLine(ImVec2(p.x, p.y + h), ImVec2(p.x + w + S(46), p.y + h), IM_COL32(0x26, 0x30, 0x5e, 255));
    ImGui::Dummy(ImVec2(0, S(1)));
    ImGui::PopID();
}
void openSounds(int tab) { if (tab >= 0) sndTab = tab; ovl = Ovl::Sounds; sStat.clear(); stopSound(); }
static void openSound(const std::string& id, int i) { ovl = Ovl::Sound; ovlBank = id; ovlArg = i; sStat.clear(); stopSound(); }
static void openEffect(int k) { ovl = Ovl::Effect; ovlArg = k; sStat.clear(); stopSound(); }
static bool Toggle2(const char* l, bool on) {
    if (on) { ImGui::PushStyleColor(ImGuiCol_Button, ImVec4(1, 0.54f, 0.17f, 1)); ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(0.11f, 0.05f, 0, 1)); ImGui::PushFont(F.bold); }
    bool r = ImGui::Button(l); if (on) { ImGui::PopFont(); ImGui::PopStyleColor(2); } return r;
}
static void listPage() {
    SndCount c = edCount();
    const char* info[3] = {"What the game plays: each effect plays one sound at a pitch and volume. Click the play button to hear it, or click an effect to choose a different sound for it.",
        "The recorded sounds effects play. Replace one with your own WAV, MP3, OGG or FLAC file and every effect that uses it changes.",
        "The instrument samples the music is played with. Replacing one changes how the music sounds. Play shows each at the pitch of note 48."};
    std::string extra; if (c.r || c.c || c.f) { std::vector<std::string> p; if (c.r) p.push_back(std::to_string(c.r) + " replaced"); if (c.c) p.push_back(std::to_string(c.c) + " changed"); if (c.f) p.push_back(std::to_string(c.f) + " effect" + (c.f > 1 ? "s" : "") + " changed"); extra = " "; for (size_t i = 0; i < p.size(); i++) extra += (i ? ", " : "") + p[i]; extra += "."; }
    ovlHeader("Sounds", std::string(info[sndTab]) + extra, [&]() {
        if (Button("Undo sound edits", false, c.r || c.c || c.f)) { SE = SoundEdits(); pcmCache.clear(); saveEdits(); }
    });
    if (Toggle2("Effects", sndTab == 0)) sndTab = 0; ImGui::SameLine(); if (Toggle2("Sounds", sndTab == 1)) sndTab = 1; ImGui::SameLine(); if (Toggle2("Music instruments", sndTab == 2)) sndTab = 2;
    ImGui::BeginChild("##slist", ImVec2(0, 0));
    if (sndTab == 0) {
        for (auto& e : effects()) {
            if (e.i == 0) continue;
            FxNow v = fxNow(e); bool ch = SE.effects.count(e.i) > 0;
            std::string what;
            if (e.simple) { what = "Sound " + std::to_string(v.sound); if (v.note != 48) what += " · pitch " + std::string(v.note > 48 ? "+" : "") + std::to_string(v.note - 48); what += " · volume " + std::to_string(v.vol); }
            else { what = "Combines other effects ("; if (e.sounds.empty()) what += "no sound"; else { what += "sound "; for (size_t i = 0; i < e.sounds.size(); i++) what += (i ? ", " : "") + std::to_string(e.sounds[i]); } what += ")"; }
            std::string mark = ch ? "changed" : (e.simple && v.sound < soundBank("fx").n && sndNow("fx", v.sound).rep ? "new sound" : "");
            const Effect* ep = &e;
            row(10000 + e.i, [ep]() { playEffect(*ep); }, "Effect " + std::to_string(e.i), what, mark, [ep]() { openEffect(ep->i); }, ("e" + std::to_string(e.i)).c_str());
        }
    } else {
        std::string id = sndTab == 2 ? "mus" : "fx"; const SoundBank& B = soundBank(id);
        for (auto& sd : B.sounds) {
            Now n = sndNow(id, sd.i); size_t u = id == "fx" ? fxUsers(sd.i).size() : 0;
            std::string meta = secs(n.samples, n.rate) + " · " + khz(n.rate) + (n.loop ? " · loops" : "");
            if (id == "fx") meta += u ? " · used by " + std::to_string(u) + " effect" + (u > 1 ? "s" : "") : " · not used by any effect";
            auto b = SE.banks.find(id); std::string mark; if (b != SE.banks.end() && b->second.count(sd.i)) mark = b->second.at(sd.i).rep ? "replaced" : "changed";
            int i = sd.i;
            row(tagSound(id, i, false), [id, i]() { playSound(id, i, false); }, std::string(SNDN(id)) + " " + std::to_string(i), meta, mark, [id, i]() { openSound(id, i); }, (id + std::to_string(i)).c_str());
        }
    }
    ImGui::EndChild();
}
static void waveform(const std::vector<int16_t>& pcm, const std::optional<Loop>& loop) {
    ImVec2 p = ImGui::GetCursorScreenPos(); float w = ImGui::GetContentRegionAvail().x, h = S(110);
    ImDrawList* dl = ImGui::GetWindowDrawList();
    dl->AddRectFilled(p, ImVec2(p.x + w, p.y + h), IM_COL32(5, 8, 22, 255), S(10));
    if (!pcm.empty()) {
        if (loop) { float a = loop->start / (float)pcm.size() * w, b = loop->end / (float)pcm.size() * w; dl->AddRectFilled(ImVec2(p.x + a, p.y), ImVec2(p.x + b, p.y + h), IM_COL32(255, 138, 43, 46)); }
        double step = pcm.size() / (double)w;
        for (int x = 0; x < (int)w; x++) {
            int lo = 0, hi = 0; size_t a = (size_t)(x * step), z = std::min(pcm.size(), (size_t)((x + 1) * step) + 1);
            for (size_t j = a; j < z; j++) { lo = std::min<int>(lo, pcm[j]); hi = std::max<int>(hi, pcm[j]); }
            float y0 = p.y + h / 2 - hi / 32768.f * h / 2, y1 = p.y + h / 2 - lo / 32768.f * h / 2;
            dl->AddRectFilled(ImVec2(p.x + x, y0), ImVec2(p.x + x + 1, std::max(y0 + 1, y1)), IM_COL32(0x46, 0xc2, 0xff, 255));
        }
        if (loop) { float a = loop->start / (float)pcm.size() * w, b = loop->end / (float)pcm.size() * w; dl->AddRectFilled(ImVec2(p.x + a, p.y), ImVec2(p.x + a + 2, p.y + h), IM_COL32(255, 138, 43, 255)); dl->AddRectFilled(ImVec2(p.x + b - 2, p.y), ImVec2(p.x + b, p.y + h), IM_COL32(255, 138, 43, 255)); }
    }
    ImGui::Dummy(ImVec2(w, h));
}
static int qualityIdx = 0; static bool matchLoud = true;
static void soundPage() {
    std::string id = ovlBank; int i = ovlArg; Now n = sndNow(id, i); const Sound& sd = *n.sd;
    bool edited = SE.banks.count(id) && SE.banks[id].count(i);
    ovlHeader(std::string(SNDN(id)) + " " + std::to_string(i) + (id == "mus" ? " (music)" : ""), "Changes here go into your edits file with your level edits. They need MI64 Recomp 1.0.6 or later and take effect when the game starts.", [&]() {
        if (Button(id == "fx" ? "All sounds" : "All instruments")) openSounds(id == "mus" ? 2 : 1);
        ImGui::SameLine(); if (Button("Reset", false, edited)) { SE.banks[id].erase(i); pcmCache.clear(); saveEdits(); }
    });
    if (ovl != Ovl::Sound) return;
    n = sndNow(id, i);
    ImGui::BeginChild("##sp", ImVec2(0, 0));
    waveform(sndPcm(id, i), n.loop);
    if (PlayButton("##pl", playingTag() == tagSound(id, i, false), S(44))) playSound(id, i, false);
    if (n.rep) { ImGui::SameLine(); if (Button(playingTag() == tagSound(id, i, true) ? "Stop original" : "Play original")) playSound(id, i, true); }
    ImGui::SameLine();
    if (Button("Replace with a sound file...")) {
        std::string path = openFileDialog("Choose a sound file", "Sound files", "*.wav;*.mp3;*.ogg;*.flac");
        if (!path.empty()) { static const double Q[3] = {22050, 16000, 11025}; bool cut = false; sStat = "Reading the file...";
            if (replaceSound(id, i, path, Q[qualityIdx], matchLoud, cut)) { std::string nm = path.substr(path.find_last_of("/\\") + 1); sStat = "Replaced with " + nm + (cut ? " (cut to 60 seconds)" : "") + "."; } }
    }
    ImGui::SameLine();
    if (Button("Save as WAV")) {
        std::string def = std::string("mi64_") + (id == "fx" ? "sound_" : "instrument_") + std::to_string(i) + ".wav";
        std::string path = saveFileDialog("Save as WAV", def.c_str(), "WAV files", "*.wav");
        if (!path.empty()) { auto b = wavBytes(sndPcm(id, i), (int)jsRound(n.rate)); sStat = writeFile(path, b.data(), b.size()) ? "Saved as " + path + "." : "Couldn't save " + path + "."; }
    }
    if (ImGui::BeginTable("##q", 2, ImGuiTableFlags_SizingStretchSame)) {
        ImGui::TableNextColumn(); Muted("Quality for a new sound"); ImGui::SetNextItemWidth(-1);
        const char* qs[3] = {"22 kHz (best)", "16 kHz", "11 kHz (smallest)"}; ImGui::Combo("##qual", &qualityIdx, qs, 3);
        ImGui::TableNextColumn(); ImGui::Dummy(ImVec2(0, S(14))); ImGui::Checkbox("Match the loudness of the original", &matchLoud);
        ImGui::EndTable();
    }
    if (!sStat.empty()) { ImGui::PushFont(F.bold); ImGui::TextWrapped("%s", sStat.c_str()); ImGui::PopFont(); }
    if (ImGui::BeginTable("##inf", 3, ImGuiTableFlags_SizingStretchSame)) {
        ImGui::TableNextColumn(); Muted("Length"); ImGui::TextUnformatted(secs(n.samples, n.rate).c_str());
        ImGui::TableNextColumn(); Muted("Plays at"); { std::string hz = std::to_string((int)jsRound(n.rate)); for (int q = (int)hz.size() - 3; q > 0; q -= 3) hz.insert(q, ","); ImGui::Text("%s Hz", hz.c_str()); }
        ImGui::TableNextColumn(); Muted("Sample"); ImGui::TextWrapped("%s", n.rep ? ("Your file: " + n.rep->name).c_str() : "Original");
        ImGui::EndTable();
    }
    // pitch and loop
    double shift = jsRound(((n.tune + n.cents / 100.0) - (n.base.tune + n.base.cents / 100.0)) * 100) / 100;
    float fPitch = (float)shift, fLs = n.loop ? (float)(n.loop->start / n.rate) : 0, fLe = n.loop ? (float)(n.loop->end / n.rate) : (float)(n.samples / n.rate); bool bLoop = (bool)n.loop;
    bool apply = false;
    if (ImGui::BeginTable("##pl2", 2, ImGuiTableFlags_SizingStretchSame)) {
        ImGui::TableNextColumn(); Muted("Pitch (semitones, 0 = as recorded)"); ImGui::SetNextItemWidth(-1); if (NumFieldF("##pitch", fPitch, "%.2f", 0.1f)) apply = true;
        ImGui::TableNextColumn(); ImGui::Dummy(ImVec2(0, S(14))); if (ImGui::Checkbox("Loop (repeats while its effect holds the note)", &bLoop)) apply = true;
        ImGui::TableNextColumn(); Muted("Loop start (seconds)"); ImGui::BeginDisabled(!bLoop); ImGui::SetNextItemWidth(-1); if (NumFieldF("##ls", fLs, "%.3f")) apply = true; ImGui::EndDisabled();
        ImGui::TableNextColumn(); Muted("Loop end (seconds)"); ImGui::BeginDisabled(!bLoop); ImGui::SetNextItemWidth(-1); if (NumFieldF("##le", fLe, "%.3f")) apply = true; ImGui::EndDisabled();
        ImGui::EndTable();
    }
    if (apply) {
        SoundEdit e = edited ? SE.banks[id][i] : SoundEdit();
        double p = std::max(-24.0, std::min(24.0, (double)fPitch)), t = n.base.tune + n.base.cents / 100.0 + p; int semis = (int)jsRound(t), c = (int)jsRound((t - semis) * 100);
        e.tune = std::max(-128, std::min(127, semis)); e.cents = std::max(-99, std::min(99, c));
        if (bLoop) { double r = n.rate; int N = n.samples; long a = std::lround(fLs * r), z = std::lround(fLe * r); a = std::max(0L, std::min((long)N - 16, a)); z = std::max(a + 16, std::min((long)N, z)); Loop L; L.start = (uint32_t)a; L.end = (uint32_t)z; e.loopSet = true; e.loop = L; }
        else { e.loopSet = true; e.loop.reset(); }
        bool sameLoop = (!e.loop && !sd.loop) || (e.loop && sd.loop && e.loop->start == sd.loop->start && e.loop->end == sd.loop->end);
        if (!e.rep && *e.tune == sd.tune && *e.cents == sd.cents && sameLoop) SE.banks[id].erase(i);
        else { if (!e.rep && sameLoop) { e.loopSet = false; e.loop.reset(); } SE.banks[id][i] = e; }
        saveEdits();
    }
    if (id == "fx") {
        auto users = fxUsers(i);
        if (users.empty()) Muted("No effect plays this sound.");
        else { Muted("Used by effect%s (click one to open it). Effects that play this sound get longer automatically when the new sound is longer.", users.size() > 1 ? "s" : "");
            for (size_t k = 0; k < users.size(); k++) { if (k) ImGui::SameLine(); std::string l = std::to_string(users[k]); ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(1, 0.54f, 0.17f, 1)); if (ImGui::SmallButton((l + "##u").c_str())) openEffect(users[k]); ImGui::PopStyleColor(); } }
    } else Muted("Instruments play at many pitches in the music. Use play and Play original to compare, and Pitch to tune a new sample to match.");
    ImGui::EndChild();
}
static void effectPage() {
    int k = ovlArg; const Effect& e = effects()[k]; FxNow v = fxNow(e); bool ch = SE.effects.count(k) > 0;
    ovlHeader("Effect " + std::to_string(k), "Effects are what the game asks for by number. Changes need MI64 Recomp 1.0.6 or later and take effect when the game starts.", [&]() {
        if (Button("All effects")) openSounds(0);
        ImGui::SameLine(); if (Button("Reset", false, ch)) { SE.effects.erase(k); saveEdits(); }
    });
    if (ovl != Ovl::Effect) return;
    ImGui::BeginChild("##ep", ImVec2(0, 0));
    if (PlayButton("##pe", playingTag() == 10000 + k, S(44))) playEffect(e);
    if (!e.simple) {
        ImGui::SameLine(); ImGui::TextWrapped("This effect starts other effects and plays %s. It can't be changed here, but you can replace the sound it uses.", e.sounds.empty() ? "no sound of its own" : ("sound " + std::to_string(e.sounds[0])).c_str());
        for (int s : e.sounds) if (s < soundBank("fx").n && Button(("Open sound " + std::to_string(s)).c_str())) openSound("fx", s);
        ImGui::EndChild(); return;
    }
    ImGui::SameLine(); if (Button("Open its sound")) openSound("fx", v.sound);
    int d = fxDur(e); auto f = SE.effects.find(k); bool autoLen = f == SE.effects.end() || !f->second.dur;
    EffectChange c = f != SE.effects.end() ? f->second : EffectChange(); bool upd = false;
    int snd = v.sound, note = v.note - 48, vol = v.vol, pan = (v.pan >> 1) - 64; float len = (float)(d / SND_TPS); bool al = autoLen;
    if (ImGui::BeginTable("##ef", 2, ImGuiTableFlags_SizingStretchSame)) {
        ImGui::TableNextColumn(); Muted("Sound"); ImGui::SetNextItemWidth(-1);
        Now sn = sndNow("fx", snd);
        if (ImGui::BeginCombo("##esnd", ("Sound " + std::to_string(snd) + " · " + secs(sn.samples, sn.rate)).c_str(), ImGuiComboFlags_HeightLarge)) {
            for (auto& sd : soundBank("fx").sounds) { Now m = sndNow("fx", sd.i); std::string l = "Sound " + std::to_string(sd.i) + " · " + secs(m.samples, m.rate) + (m.rep ? " · replaced" : "");
                if (ImGui::Selectable(l.c_str(), sd.i == snd)) { snd = sd.i; upd = true; } }
            ImGui::EndCombo();
        }
        ImGui::TableNextColumn(); Muted("Pitch (semitones)"); ImGui::SetNextItemWidth(-1); if (NumField("##enote", note, true)) upd = true;
        ImGui::TableNextColumn(); Muted("Volume (0 to 127)"); ImGui::SetNextItemWidth(-1); if (NumField("##evol", vol, true)) upd = true;
        ImGui::TableNextColumn(); Muted("Left / right (-64 to 63, 0 = centre)"); ImGui::SetNextItemWidth(-1); if (NumField("##epan", pan, true)) upd = true;
        ImGui::TableNextColumn(); Muted("Length (seconds)"); ImGui::BeginDisabled(d >= 0x7FFF || al); ImGui::SetNextItemWidth(-1); if (NumFieldF("##elen", len, d >= 0x7FFF ? "held" : "%.2f")) upd = true; ImGui::EndDisabled();
        ImGui::TableNextColumn(); ImGui::Dummy(ImVec2(0, S(14))); ImGui::BeginDisabled(d >= 0x7FFF); if (ImGui::Checkbox("Length follows the sound", &al)) upd = true; ImGui::EndDisabled();
        ImGui::EndTable();
    }
    Muted(d >= 0x7FFF ? "This effect holds its note until the game stops it (engines, alarms and the like)." : "The game cuts the sound when the length runs out.");
    if (upd) {
        EffectChange n2;
        int nt = std::max(0, std::min(127, 48 + note)), vl = std::max(0, std::min(127, vol)), pn = std::max(0, std::min(255, ((std::max(-64, std::min(63, pan)) + 64) << 1) | (e.pan & 1)));
        if (snd != e.sound) n2.sound = snd; if (nt != e.note) n2.note = nt; if (vl != e.vol) n2.vol = vl; if (pn != e.pan) n2.pan = pn;
        if (!al && e.dur < 0x7FFF) n2.dur = std::max(1, std::min(0x7FFE, (int)jsRound(len * SND_TPS)));
        try { EffectChange full; full.sound = n2.sound.value_or(e.sound); full.note = n2.note.value_or(e.note); full.vol = n2.vol.value_or(e.vol); full.pan = n2.pan.value_or(e.pan); full.dur = n2.dur.value_or(e.dur); effectBytes(e, full);
            if (n2.sound || n2.note || n2.vol || n2.pan || n2.dur) SE.effects[k] = n2; else SE.effects.erase(k); saveEdits(); }
        catch (std::exception& ex) { sStat = ex.what(); }
        (void)c;
    }
    if (!sStat.empty()) { ImGui::PushFont(F.bold); ImGui::TextWrapped("%s", sStat.c_str()); ImGui::PopFont(); }
    ImGui::EndChild();
}
void drawSoundsBody() {
    if (ovl == Ovl::Sounds) listPage();
    else if (ovl == Ovl::Sound) soundPage();
    else if (ovl == Ovl::Effect) effectPage();
}

}  // namespace app
