// MI64 Level Editor (native): editor state and screens.
#pragma once
#include "core.h"
#include <functional>
#include <string>
#include <vector>

struct ImFont;

namespace app {

using namespace mi64;

// A placement as the editor shows it: the level's own placements, then copies the player added.
struct EPl {
    int i = 0, x = 0, y = 0, z = 0, rx = 0, ry = 0, rz = 0;
    std::string label;
    std::vector<std::string> roles;
    std::optional<ModelRef> model;
    int ox = 0, oy = 0, oz = 0, ory = 0;      // as in the ROM
    int added = -1;                           // index into EdLevel::adds for a copy
    std::vector<int> objs;                    // scripts whose object starts here (guards, characters, objects, items)
};
struct EProp { Prop p; bool added = false; std::string m0; };
struct EdLevel {
    Level* L = nullptr;
    std::vector<EPl> pl;
    std::vector<EProp> props;
    std::vector<Added> adds;
    std::set<int> dels;
    std::map<int, std::map<int, OpEdit>> ops;  // script -> operand offset -> value
    std::map<int, std::string> obj, dlg;       // latin-1 text
    std::vector<int> ethan;                    // placements where Ethan starts
    unsigned mapTex = 0; int texW = 0, texH = 0;
    std::string mapTexKey;                     // scenery edits the map picture was drawn with
    BoxEdits bx;                               // collision boxes changed, deleted and added
};

struct Fonts { ImFont *body = nullptr, *bold = nullptr, *title = nullptr, *big = nullptr, *small = nullptr, *mono = nullptr; };

extern std::vector<EdLevel> D;
extern int cur;                // current level index in D
extern bool editing, mode3d, showPl, showBx, showModels;
extern int picked;             // placement index, -1 none
extern std::set<std::string> hideCat;
extern Fonts F;
extern float uiScale;
extern std::string status;     // shown under the edit buttons
extern SoundEdits SE;

// edits.cpp
bool changed(const EPl& p);
bool isDel(const EdLevel& l, const EPl& p);
void applyObjs(EdLevel& l);
std::optional<double> tooClose(const EdLevel& l, const EPl& p);
const int NEAR_DIST = 1200;
int curOp(const EdLevel& l, int k, int off, int orig);
void setOp(EdLevel& l, int k, int off, int n, int v, int orig);
int opCount(const EdLevel& l);
int textCount(const EdLevel& l);
void updateModels(EdLevel& l, int k);
std::string patchText();
void saveEdits();
void loadEdits();
void undoAll();
std::string cat(const EPl& p);
std::string lvlName(const EdLevel& l);
std::string label(const EdLevel& l);
struct MissionGroup { std::string name; std::vector<std::pair<std::string, std::string>> levels; };
const std::vector<MissionGroup>& missions();
std::string levelShortName(const std::string& pack);
struct SndCount { int r = 0, c = 0, f = 0; };
SndCount edCount();
SoundPatch soundPatchLines();
std::string esc(const std::string& s);

// scenery_state.cpp: scenery pieces, map objects and collision boxes
enum class PM { Obj, Scen, Box };              // what Edit works on
extern PM pm;
extern bool carryOn;                           // floors on a piece go with it
extern std::map<int, SceneryEdits> SC;         // by map: shared by every level drawn on that map
enum { SEL_NONE = 0, SEL_PIECE, SEL_COPY, SEL_NAMED, SEL_BOX };
struct Sel { int kind = SEL_NONE, m = -1, i = -1; bool operator==(const Sel& o) const { return kind == o.kind && m == o.m && i == o.i; } };
extern Sel sel;                                // the selection when it isn't a marker (then picked is -1)
void select(const Sel& s);
void clearSel();
struct BoxNow { int i = 0; int r[5]{}; int dir = 0; double slope = 0; bool added = false, gone = false, changed = false; int src = 0; };
std::vector<BoxNow> boxList(const EdLevel& l);
void setBox(EdLevel& l, int i, const int r[5], int dir);
struct NamedNow { int k = 0; std::string name; Named o; int x = 0, y = 0, z = 0, ry = 0; std::vector<int> props; bool moved = false; };
std::vector<NamedNow> namedList(const EdLevel& l);
std::optional<NamedNow> namedNow(const EdLevel& l, int k);
bool propPos(const EdLevel& l, const EProp& q, double& x, double& y, double& z, double& ry);
const Piece* selPiece(const Sel& s, Xf& t);
std::vector<Tri3> selTris(const Sel& s);
struct SceneryItem { Sel sel; bool hidden = false; std::vector<Tri3> tris; double bb[6]{}; };
const std::vector<SceneryItem>& sceneryItems(int m);
void trisBB(const std::vector<Tri3>& tris, double bb[6]);
std::vector<int> boxesOn(const EdLevel& l, int m, int i, const Xf& t);
BoxEd carryRect(const Piece& p, const BoxNow& b, const Xf& t0, const Xf& t1);
int carryMove(EdLevel& l, const Sel& s, const Xf& t0, const Xf& t1);
void setPieceT(const Sel& s, const Xf& t);       // a piece's or copy's placement (keeps hidden)
void cleanPiece(int m, int i);                   // drops an edit that changes nothing
const SceneryEdits* scGeo(int m);                // nullptr when the map has no piece edits
void scChanged(bool geo = true);                 // after a scenery edit: save, redraw
void bxChanged();
bool rayTri(const double o[3], const double d[3], const Tri3& t, double& k);

// ui.cpp
void initUi();
bool overMapArea(float x, float y);
void gesture2(float cx, float cy, float dx, float dy, float scale);
void frame(int w, int h);       // whole window, once per frame
void pickLevel(int idx);
bool openRom(const std::string& path, std::string& err);
void fit2d();
void fit3d();

// view3d.cpp
void gesture3d(float mx, float my, float dx, float dy, float scale);
void mapEdited3d();             // the map's scenery changed: rebuild its 3D mesh, keep the camera
void draw3d(int x, int y, int w, int h, int fbh);   // GL drawing into the given window rectangle
void input3d(float mx, float my, bool hovered);
void refresh3d();
void reset3d();
void pad3d();                   // on-screen buttons, drawn with ImGui over the 3D view
extern bool v3helpShown;

// sounds_ui.cpp
void openSounds(int tab = -1);
void drawSoundsBody();
void loadSounds(const std::vector<std::string>& lines);
void saveSoundLines(std::vector<std::string>& out);

// overlays (ui.cpp)
enum class Ovl { None, Scripts, Code, Text, Sounds, Sound, Effect };
extern Ovl ovl;
extern int ovlArg, ovlArg2;
extern std::string ovlBank;

// platform.cpp
std::string configDir();
bool readFile(const std::string& path, std::vector<uint8_t>& out);
bool writeFile(const std::string& path, const void* data, size_t n);
std::string openFileDialog(const char* title, const char* filterName, const char* patterns);
std::string saveFileDialog(const char* title, const char* defName, const char* filterName, const char* pattern);
std::string sendEditsToGame(const std::string& path);   // Android: hands an edits file to MI64 Recomp
void setClipboard(const std::string& s);
std::string settingGet(const std::string& key);
void settingSet(const std::string& key, const std::string& v);

// audio.cpp
void playPcm(const std::vector<int16_t>& pcm, double rate, const std::optional<Loop>& loop, double vol, double pan, double secs, int tag);
void stopSound();
int playingTag();               // -1 when nothing is playing

// widgets (ui.cpp)
bool Button(const char* label, bool primary = false, bool enabled = true);
bool PlayButton(const char* id, bool playing, float size = 0);
bool NumField(const char* id, int& value, bool steps = false);        // applies when editing ends
bool NumFieldF(const char* id, float& value, const char* fmt, float step = 0);
void Tag(const char* text, unsigned col);
void Muted(const char* fmt, ...);
void Warn(const std::string& text);
unsigned catColor(const std::string& c);
void ovlHeader(const std::string& title, const std::string& info, const std::function<void()>& buttons);

}  // namespace app
