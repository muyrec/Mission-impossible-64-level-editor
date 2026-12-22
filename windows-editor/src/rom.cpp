// ROM loading, archives and small helpers.
#include "core.h"
#include <cmath>
#include <stdexcept>
#include "miniz.h"

namespace mi64 {

const uint32_t ARC_MAPS = 0x8FFCC0, ARC_CHARS = 0x487550, ARC_ITEMS = 0x801470, ARC_MODELS = 0x310280;
static const char* ROM_SHA1 = "7546d5df1fc93fed8205a066f1333fd7dd50c1e1";
static Bytes g_rom;
static std::map<uint32_t, Archive> g_arcs;
static std::map<uint64_t, std::unique_ptr<Bytes>> g_files;
void clearLevelCaches();

double jsRound(double v) { return std::floor(v + 0.5); }
int clamp16(double v) { if (std::isnan(v)) v = 0; v = jsRound(v); return (int)std::max(-32768.0, std::min(32767.0, v)); }

static uint32_t crcT[256];
std::string crc32hex(const uint8_t* b, size_t n) {
    if (!crcT[1]) for (uint32_t i = 0; i < 256; i++) { uint32_t c = i; for (int k = 0; k < 8; k++) c = c & 1 ? 0xEDB88320u ^ (c >> 1) : c >> 1; crcT[i] = c; }
    uint32_t c = 0xFFFFFFFFu; for (size_t i = 0; i < n; i++) c = crcT[(c ^ b[i]) & 255] ^ (c >> 8);
    char s[9]; snprintf(s, sizeof s, "%08x", c ^ 0xFFFFFFFFu); return s;
}
std::string hexOf(const uint8_t* b, size_t o, size_t n) {
    static const char* H = "0123456789abcdef"; std::string s; s.resize(n * 2);
    for (size_t i = 0; i < n; i++) { s[2 * i] = H[b[o + i] >> 4]; s[2 * i + 1] = H[b[o + i] & 15]; }
    return s;
}
std::string hex7(uint32_t v) { char s[16]; snprintf(s, sizeof s, "%07X", v); return s; }
// Text the game can show: line breaks become $, anything outside printable ASCII becomes ?, at most 255 characters.
std::string cleanText(const std::string& t) {
    std::string o; bool nl = false;
    for (unsigned char c : t) {
        if (c == '\r' || c == '\n') { if (!nl) o += '$'; nl = true; continue; }
        nl = false; o += (c >= 0x20 && c <= 0x7E) ? (char)c : '?';
    }
    if (o.size() > 255) o.resize(255);
    return o;
}
std::string latin1ToUtf8(const std::string& s) {
    std::string o; for (unsigned char c : s) { if (c < 0x80) o += (char)c; else { o += (char)(0xC0 | c >> 6); o += (char)(0x80 | (c & 0x3F)); } } return o;
}
std::string utf8ToLatin1(const std::string& s) {
    // Each UTF-8 character becomes one byte (characters past U+00FF become '?'), like a JS string of char codes.
    std::string o;
    for (size_t i = 0; i < s.size();) {
        unsigned char c = s[i]; uint32_t cp; int n;
        if (c < 0x80) { cp = c; n = 1; } else if ((c & 0xE0) == 0xC0) { cp = c & 31; n = 2; } else if ((c & 0xF0) == 0xE0) { cp = c & 15; n = 3; } else { cp = c & 7; n = 4; }
        for (int k = 1; k < n && i + k < s.size(); k++) cp = cp << 6 | (s[i + k] & 63);
        i += n; o += cp <= 0xFF ? (char)cp : '?';
        // characters outside the BMP are two UTF-16 units in JS; each becomes '?' after cleanText anyway
        if (cp > 0xFFFF) o += '?';
    }
    return o;
}

// ---------- SHA-1 (ROM check) ----------
static std::string sha1hex(const Bytes& m) {
    uint32_t h[5] = {0x67452301, 0xEFCDAB89, 0x98BADCFE, 0x10325476, 0xC3D2E1F0};
    uint64_t bits = (uint64_t)m.size() * 8;
    size_t total = ((m.size() + 9 + 63) / 64) * 64;
    auto byteAt = [&](size_t i) -> uint8_t {
        if (i < m.size()) return m[i];
        if (i == m.size()) return 0x80;
        if (i >= total - 8) return (uint8_t)(bits >> (8 * (total - 1 - i)));
        return 0;
    };
    uint32_t w[80];
    for (size_t blk = 0; blk < total; blk += 64) {
        if (blk + 64 <= m.size()) for (int i = 0; i < 16; i++) w[i] = u32(m.data(), blk + 4 * i);
        else for (int i = 0; i < 16; i++) w[i] = (uint32_t)byteAt(blk + 4 * i) << 24 | (uint32_t)byteAt(blk + 4 * i + 1) << 16 | (uint32_t)byteAt(blk + 4 * i + 2) << 8 | byteAt(blk + 4 * i + 3);
        for (int i = 16; i < 80; i++) { uint32_t x = w[i - 3] ^ w[i - 8] ^ w[i - 14] ^ w[i - 16]; w[i] = x << 1 | x >> 31; }
        uint32_t a = h[0], b = h[1], c = h[2], d = h[3], e = h[4];
        for (int i = 0; i < 80; i++) {
            uint32_t f, k;
            if (i < 20) { f = (b & c) | (~b & d); k = 0x5A827999; } else if (i < 40) { f = b ^ c ^ d; k = 0x6ED9EBA1; }
            else if (i < 60) { f = (b & c) | (b & d) | (c & d); k = 0x8F1BBCDC; } else { f = b ^ c ^ d; k = 0xCA62C1D6; }
            uint32_t t = (a << 5 | a >> 27) + f + e + k + w[i]; e = d; d = c; c = b << 30 | b >> 2; b = a; a = t;
        }
        h[0] += a; h[1] += b; h[2] += c; h[3] += d; h[4] += e;
    }
    char s[41]; for (int i = 0; i < 5; i++) snprintf(s + 8 * i, 9, "%08x", h[i]); return s;
}

// ---------- ROM ----------
RomInfo loadRom(Bytes b) {
    if (b.size() < 0x1000) throw std::runtime_error("This file isn't an N64 ROM.");
    if (b[0] == 0x80 && b[1] == 0x37) {}
    else if (b[0] == 0x37 && b[1] == 0x80) { for (size_t i = 0; i + 1 < b.size(); i += 2) std::swap(b[i], b[i + 1]); }
    else if (b[0] == 0x40 && b[1] == 0x12) { for (size_t i = 0; i + 3 < b.size(); i += 4) { std::swap(b[i], b[i + 3]); std::swap(b[i + 1], b[i + 2]); } }
    else throw std::runtime_error("This file isn't an N64 ROM.");
    std::string name((const char*)&b[0x20], 0x14);
    while (!name.empty() && (name.back() == ' ' || name.back() == 0)) name.pop_back();
    if (name.rfind("MISSION IMPOSSIBLE", 0) != 0) throw std::runtime_error("This ROM isn't Mission: Impossible (it says \"" + latin1ToUtf8(name) + "\").");
    if (b[0x3E] != 0x45) throw std::runtime_error("This is a non-USA version of Mission: Impossible. The editor needs the USA ROM.");
    std::string h = sha1hex(b);
    if (h != ROM_SHA1) throw std::runtime_error("This Mission: Impossible ROM is a different revision or modified (SHA-1 " + h.substr(0, 12) + "...). The editor needs the original USA ROM.");
    g_rom = std::move(b);
    clearCache();
    return {name, h};
}
bool romReady() { return !g_rom.empty(); }
const Bytes& rom() { return g_rom; }
void clearCache() { g_arcs.clear(); g_files.clear(); clearLevelCaches(); }

const Archive& archive(uint32_t off) {
    auto it = g_arcs.find(off); if (it != g_arcs.end()) return it->second;
    Archive A; A.off = off;
    if (off + 8 <= g_rom.size() && memcmp(&g_rom[off], "Burp", 4) == 0) {
        A.n = u32(g_rom.data(), off + 4);
        for (uint32_t i = 0; i < A.n && off + 8 + 20 * i + 20 <= g_rom.size(); i++) {
            size_t p = off + 8 + 20 * i;
            A.ents.push_back({u32(g_rom.data(), p), u32(g_rom.data(), p + 4), u32(g_rom.data(), p + 8), u32(g_rom.data(), p + 12), u32(g_rom.data(), p + 16)});
        }
    }
    return g_arcs[off] = A;
}
const Bytes* file(uint32_t arc, int i) {
    uint64_t key = (uint64_t)arc << 20 | (uint32_t)i;
    auto it = g_files.find(key); if (it != g_files.end()) return it->second.get();
    const Archive& A = archive(arc);
    std::unique_ptr<Bytes> d;
    if (i >= 0 && i < (int)A.ents.size() && A.ents[i].us) {
        const Entry& e = A.ents[i];
        size_t start = (size_t)arc + e.o;
        if (start + e.ps <= g_rom.size()) {
            if (e.fl & 0x04000000) {
                d.reset(new Bytes(e.us));
                size_t outLen = tinfl_decompress_mem_to_mem(d->data(), d->size(), &g_rom[start], e.ps, 0);
                if (outLen == TINFL_DECOMPRESS_MEM_TO_MEM_FAILED) d.reset(); else d->resize(outLen);
            } else d.reset(new Bytes(g_rom.begin() + start, g_rom.begin() + start + e.ps));
        }
    }
    const Bytes* r = d.get();
    g_files[key] = std::move(d);
    return r;
}

}  // namespace mi64
