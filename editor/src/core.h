// MI64 Level Editor core: reads the player's own Mission: Impossible (USA) ROM and writes edits files.
// A C++ port of the web editor's mi64data.js; the two must produce the same edits files.
#pragma once
#include <array>
#include <cstdint>
#include <cstring>
#include <map>
#include <memory>
#include <optional>
#include <set>
#include <string>
#include <unordered_map>
#include <vector>

namespace mi64 {

using Bytes = std::vector<uint8_t>;

// ---------- small helpers ----------
inline uint32_t u32(const uint8_t* b, size_t o) { return (uint32_t)b[o] << 24 | (uint32_t)b[o + 1] << 16 | (uint32_t)b[o + 2] << 8 | b[o + 3]; }
inline int32_t i32(const uint8_t* b, size_t o) { return (int32_t)u32(b, o); }
inline int s16(const uint8_t* b, size_t o) { return (int16_t)(uint16_t)(b[o] << 8 | b[o + 1]); }
inline int u16(const uint8_t* b, size_t o) { return b[o] << 8 | b[o + 1]; }
inline int le16s(const uint8_t* b, size_t o) { return (int16_t)(uint16_t)(b[o] | b[o + 1] << 8); }
inline int le16u(const uint8_t* b, size_t o) { return b[o] | b[o + 1] << 8; }
inline void put16(uint8_t* b, size_t o, int v) { b[o] = (v >> 8) & 255; b[o + 1] = v & 255; }
inline void put32(uint8_t* b, size_t o, uint32_t v) { b[o] = v >> 24; b[o + 1] = (v >> 16) & 255; b[o + 2] = (v >> 8) & 255; b[o + 3] = v & 255; }
double jsRound(double v);                  // Math.round: halves round up
int clamp16(double v);
std::string crc32hex(const uint8_t* b, size_t n);
inline std::string crc32hex(const Bytes& b) { return crc32hex(b.data(), b.size()); }
std::string hexOf(const uint8_t* b, size_t o, size_t n);
std::string hex7(uint32_t v);              // level pack name, e.g. 0BE1E00
std::string cleanText(const std::string& t);
std::string latin1ToUtf8(const std::string& s);
std::string utf8ToLatin1(const std::string& s);

// ---------- ROM and archives ----------
struct Entry { uint32_t us, ps, id, o, fl; };
struct Archive { uint32_t off = 0, n = 0; std::vector<Entry> ents; };
extern const uint32_t ARC_MAPS, ARC_CHARS, ARC_ITEMS, ARC_MODELS;

struct RomInfo { std::string name, sha1; };
// Loads and checks the ROM (any byte order). Throws std::runtime_error with a message for the player.
RomInfo loadRom(Bytes data);
bool romReady();
const Bytes& rom();
const Archive& archive(uint32_t off);
const Bytes* file(uint32_t arc, int i);   // unpacked file, or nullptr
void clearCache();

// ---------- levels ----------
struct ModelRef { int body; std::optional<int> item; };
struct Placement {
    int i = 0, x = 0, y = 0, z = 0, rx = 0, ry = 0, rz = 0, type = 0;
    std::string label;
    std::vector<std::string> roles;
    std::vector<int> scripts;
    std::optional<ModelRef> model;
};
struct Script {
    int n = 0;
    std::optional<int> cls, kind;
    int size = 0;
    std::vector<int> place;
    std::optional<int> spawn;
    std::string label;
};
struct Prop {   // a model the level's scripts spawn: on a placement (with offsets) or at a fixed spot
    int script = 0;
    std::string model, label;
    std::optional<int> place;
    std::optional<int> nk;   // the map object it stands on, when it has no marker
    double dx = 0, dy = 0, dz = 0, x = 0, y = 0, z = 0, ry = 0;
};
struct Level {
    std::string pack;
    uint32_t packOff = 0;
    int map = 0;
    std::vector<std::string> objectives;
    std::vector<Placement> placements;
    std::vector<std::array<double, 7>> boxes;
    std::vector<Script> scripts;
    std::vector<Prop> props;
    int n0 = 0, nScripts = 0;
};
std::vector<Level>& levels();
std::optional<double> water(int map);

// ---------- graphics ----------
struct Texture { int w = 0, h = 0, cms = 0, cmt = 0; bool alpha = false; Bytes rgba; };
struct Group { int tex = -1; int n = 0; std::vector<float> pos; Bytes col; std::vector<float> uv; };
struct Mesh { int tris = 0; double bbox[6]{}; std::vector<Texture> textures; std::vector<Group> groups; };
struct Map2D { int w = 0, h = 0; double x0 = 0, x1 = 0, z0 = 0, z1 = 0, lo = 0, hi = 0; int tris = 0; Bytes rgba; };
const Mesh* mesh3d(int map);
const Map2D* map2d(int map);
const Mesh* model(const std::string& key);   // chr_NNN, dof_NNN, itm_NNN

// ---------- scripts ----------
struct Arg { bool imm = false; bool known = false; int v = 0; int off = -1; int n = 0; int varAddr = -1; };
struct Call { int a = 0; bool store = false; int id = 0; std::vector<Arg> args; Arg addr, val; };
struct Found { std::vector<Arg> args; int a = 0; };
struct RecInfo { int c = 0; std::vector<uint32_t> offs; };
RecInfo recInfo(const Bytes& f1);
Bytes recordOf(const Level& l, int k);
std::map<int, Found> effective(const Bytes& rec);
std::vector<Call> recCalls(const Bytes& rec);
struct Tok { char t; std::string s; int v = 0, off = -1, n = 0, to = 0; };   // t: s text, v var, n number, L label link, c comment
struct Line { int a = 0; bool label = false; std::vector<Tok> toks; };
struct Listing { std::vector<Line> lines; int start = 0, end = 0; bool ok = false; };
Listing decompile(const Bytes& rec, const Level* lvl);

struct DlgRef { int k, off, n; };
struct DlgLine { int off, len; std::string text; std::vector<DlgRef> refs; };
struct Dialogue { std::vector<DlgLine> lines; std::map<int, int> byOff; int loose = 0; size_t size = 0; };
const Dialogue& dialogue(const Level& l);
struct Objective { int flag; std::string text; };
std::vector<Objective> objectives(const Level& l);

struct Setting { std::string key; int v, off, n; };
std::vector<Setting> settings(const Level& l, int k);
struct CatEntry { int v, count; std::string pack, who; };
struct Catalog { std::vector<CatEntry> body, item, anim; };
const Catalog& catalog();
std::optional<std::string> kindModel(const Level& l, int cls, int kind);
struct Kind { int v; std::string name; };
std::vector<Kind> objectKinds(const Level& l);
bool canCopy(const Level& l, int k);
std::optional<int> spawnOf(const Level& l, int k);

// ---------- scenery: map pieces, the map's named objects, walkable-area boxes ----------
struct P3 { double x = 0, y = 0, z = 0; };
using Tri3 = std::array<P3, 3>;
struct Piece {
    int i = 0; uint32_t node = 0, dl = 0, end = 0;          // tree leaf, display list, its end (B8)
    std::vector<std::pair<uint32_t, int>> runs;             // vertex loads: offset, count
    bool lit = false, dup = false; int cell = 0;
    double bb[6]{}, c[3]{};
    std::vector<Tri3> tris;
};
struct Cell { uint32_t rec = 0; std::vector<int> pieces; };
struct Named { int k = 0; uint32_t off = 0; std::string name; int x = 0, y = 0, z = 0, ry = 0; };
struct Scenery { int m = 0; size_t size = 0; std::vector<Piece> pieces; std::vector<Cell> cells; std::vector<Named> named; };
const Scenery* scenery(int m);
struct Xf { double dx = 0, dy = 0, dz = 0, ry = 0; bool moved() const { return dx || dy || dz || ry; } };   // turn ry degrees round the piece's centre, then move
struct PieceEd { Xf t; bool hide = false; };
struct CopyEd { int i = 0; Xf t; };
struct NamedEd { int x = 0, y = 0, z = 0, ry = 0; };
struct SceneryEdits {
    std::map<int, PieceEd> p; std::vector<CopyEd> c; std::map<int, NamedEd> n;
    bool geoEmpty() const { return p.empty() && c.empty(); }
    bool empty() const { return geoEmpty() && n.empty(); }
    std::string geoKey() const;                             // identifies the piece edits (for caches)
};
P3 pieceXf(const Piece& p, const Xf& t, double x, double y, double z);
std::vector<Tri3> pieceTris(int m, int i, const Xf& t);
struct EditedMap { Bytes b; std::vector<std::pair<uint32_t, uint32_t>> hidden; };
EditedMap editedMap(int m, const SceneryEdits& E);
struct BoxEd { int r[5]{}; int dir = -1; };                // x0, floor y, z0, x1, z1; ramp direction (-1 keeps it)
struct BoxAdd { int s = 0; BoxEd b; };
struct BoxEdits {
    std::map<int, BoxEd> e; std::vector<int> d; std::vector<BoxAdd> a;
    bool empty() const { return e.empty() && d.empty() && a.empty(); }
};
const int BOX_GONE = -32000;
Bytes boxFile(const Level& l, const BoxEdits& BE);
Bytes zoneFile(const Level& l, const BoxEdits& BE);       // empty when nothing changes
const Mesh* mesh3d(int map, const SceneryEdits* E);
const Map2D* map2d(int map, const SceneryEdits* E);

// ---------- edits file ----------
struct OpEdit { int v, n; };
struct Added { int from, place, x, y, z, ry; };
struct LevelEdits {
    std::vector<Placement> moved;            // i, x, y, z, rx, ry, rz
    std::vector<int> deleted;
    std::vector<Added> added;
    std::map<int, std::map<int, OpEdit>> ops;   // script -> operand offset -> value
    std::map<int, std::string> dlg;          // line offset -> text
    std::optional<std::vector<std::string>> obj;
    std::optional<BoxEdits> boxes;
};
struct PatchLines { std::vector<std::string> grow, file; };
PatchLines levelPatch(const Level& l, const LevelEdits& st);
PatchLines mapPatch(int m, const SceneryEdits& E);

// ---------- sounds ----------
struct Loop { uint32_t start = 0, end = 0, count = 0xFFFFFFFF; int16_t state[16]{}; bool hasState = false; };
struct Sound { int i = 0; std::string bank; uint32_t w = 0, base = 0, len = 0; int order = 2, npred = 4; std::vector<int16_t> book; int samples = 0; int tune = 0, cents = 0; std::optional<Loop> loop; };
struct SoundBank { std::string id, name; const Bytes* ctl = nullptr; uint32_t tbl = 0, tblLen = 0; int n = 0; uint32_t oa = 0, ob = 0, oc = 0; std::vector<Sound> sounds; };
struct Effect { int i = 0; uint32_t addr = 0, rom = 0, slot = 0; bool simple = false; std::vector<int> sounds; int sound = 0, pan = 0, vol = 0, note = 0, dur = 0; uint8_t env[7]{}; };
struct EffectChange { std::optional<int> sound, note, vol, pan, dur; };
struct Replacement { Bytes data; std::vector<int16_t> book; int npred = 4; int samples = 0; double rate = 22050; std::string name; };
struct SoundEdit { std::optional<int> tune, cents; bool loopSet = false; std::optional<Loop> loop; std::optional<Replacement> rep; };
struct SoundEdits { std::map<std::string, std::map<int, SoundEdit>> banks; std::map<int, EffectChange> effects; };
struct TuneCents { int tune, cents; };
extern const double SND_OUT, SND_TPS;
const SoundBank& soundBank(const std::string& id);
double soundRate(int tune, int cents, int note = 48);
TuneCents tuneFor(double rate);
std::vector<int16_t> adpcmDecode(const uint8_t* data, size_t n, int order, int npred, const std::vector<int16_t>& book);
std::vector<int16_t> decodeSound(const Sound& s);
struct Encoded { Bytes data; std::vector<int16_t> book; int npred = 4, samples = 0; };
Encoded adpcmEncode(const std::vector<int16_t>& pcm, int npred = 4);
void loopState(const std::vector<int16_t>& pcm, uint32_t start, int16_t out[16]);
const std::vector<Effect>& effects();
Bytes effectBytes(const Effect& e, const EffectChange& ch);   // throws if it doesn't fit
struct SoundPatch { std::vector<std::string> sound, rom; };
SoundPatch soundPatch(const SoundEdits& ed, const std::map<int, EffectChange>& fx);

}  // namespace mi64
