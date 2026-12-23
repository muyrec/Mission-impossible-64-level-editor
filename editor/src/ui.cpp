// Screens: ROM picker, header, 2D map, side panel, and the Scripts / code / Text overlays.
#include "app.h"
#include <SDL.h>
#include "gl_compat.h"
#include <algorithm>
#include <cmath>
#include <cstdarg>
#include "imgui.h"
#include "imgui_internal.h"

namespace app {

void set3dRect(int x, int y, int w, int h, bool on);
unsigned glTexture(const uint8_t* rgba, int w, int h, int wrapS, int wrapT, bool mip, float& us, float& vs);

Ovl ovl = Ovl::None;
int ovlArg = 0, ovlArg2 = 0;
std::string ovlBank;
static std::string gateMsg;
static bool romOk = false;
struct View { float s = 1, tx = 0, ty = 0; } view;
static ImVec2 mapPos, mapSize;
static bool needFit = true;

// ---------- colours ----------
static ImU32 C(unsigned rgb, int a = 255) { return IM_COL32((rgb >> 16) & 255, (rgb >> 8) & 255, rgb & 255, a); }
static ImVec4 V4(unsigned rgb, float a = 1) { return ImVec4(((rgb >> 16) & 255) / 255.f, ((rgb >> 8) & 255) / 255.f, (rgb & 255) / 255.f, a); }
const unsigned BG = 0x070b22, PANEL = 0x0f1638, INK = 0xe8ecff, MUTE = 0x9aa6d6, LINE = 0x26305e, ACC = 0xff8a2b, BOX = 0x46c2ff, HEAD = 0x0c1248, RED = 0xff4d5e;
unsigned catColor(const std::string& c) {
    static const std::map<std::string, unsigned> M = {{"Ethan start", 0x2ee6a6}, {"Guard", 0xff4d5e}, {"Character", 0xffb020}, {"Trigger zone", 0xb48cff}, {"Door", 0x46c2ff},
        {"Crate", 0xc99a6a}, {"Object", 0xff8a2b}, {"Item", 0xffe066}, {"Waypoint", 0x9aa6d6}, {"Marker", 0x59648f}};
    auto f = M.find(c); return f == M.end() ? 0x59648f : f->second;
}
static const char* CATS[] = {"Ethan start", "Guard", "Character", "Trigger zone", "Door", "Crate", "Object", "Item", "Waypoint", "Marker"};
static float S(float v) { return v * uiScale; }

void initUi() {
    ImGuiStyle& s = ImGui::GetStyle();
    s.WindowRounding = 0; s.ChildRounding = S(12); s.FrameRounding = S(9); s.PopupRounding = S(10); s.GrabRounding = S(6); s.ScrollbarRounding = S(8);
    s.FramePadding = ImVec2(S(12), S(9)); s.ItemSpacing = ImVec2(S(8), S(8)); s.WindowPadding = ImVec2(S(16), S(14)); s.ScrollbarSize = S(14);
    s.FrameBorderSize = 1; s.ChildBorderSize = 1; s.WindowBorderSize = 0; s.PopupBorderSize = 1;
    ImVec4* c = s.Colors;
    c[ImGuiCol_Text] = V4(INK); c[ImGuiCol_TextDisabled] = V4(MUTE); c[ImGuiCol_WindowBg] = V4(PANEL); c[ImGuiCol_ChildBg] = V4(PANEL, 0);
    c[ImGuiCol_PopupBg] = V4(0x111a44); c[ImGuiCol_Border] = V4(LINE); c[ImGuiCol_FrameBg] = V4(0x151d4d); c[ImGuiCol_FrameBgHovered] = V4(0x1d2763);
    c[ImGuiCol_FrameBgActive] = V4(0x233076); c[ImGuiCol_Button] = V4(0x151d4d); c[ImGuiCol_ButtonHovered] = V4(0x1f2a6a); c[ImGuiCol_ButtonActive] = V4(ACC);
    c[ImGuiCol_Header] = V4(0x1f2a6a); c[ImGuiCol_HeaderHovered] = V4(0x26337d); c[ImGuiCol_HeaderActive] = V4(0x2c3a8c); c[ImGuiCol_CheckMark] = V4(ACC);
    c[ImGuiCol_SliderGrab] = V4(ACC); c[ImGuiCol_SliderGrabActive] = V4(0xffa457); c[ImGuiCol_ScrollbarBg] = V4(BG, 0.4f); c[ImGuiCol_ScrollbarGrab] = V4(0x2c3770);
    c[ImGuiCol_Separator] = V4(LINE); c[ImGuiCol_TextSelectedBg] = V4(ACC, 0.35f); c[ImGuiCol_NavCursor] = V4(0xffffff); c[ImGuiCol_ModalWindowDimBg] = ImVec4(0, 0, 0, 0.55f);
}

// ---------- widgets ----------
bool Button(const char* label, bool primary, bool enabled) {
    if (!enabled) ImGui::BeginDisabled();
    if (primary) { ImGui::PushStyleColor(ImGuiCol_Button, V4(ACC)); ImGui::PushStyleColor(ImGuiCol_ButtonHovered, V4(0xffa04f)); ImGui::PushStyleColor(ImGuiCol_ButtonActive, V4(0xffb877)); ImGui::PushStyleColor(ImGuiCol_Text, V4(0x1d0d00)); ImGui::PushStyleColor(ImGuiCol_Border, V4(ACC)); }
    ImGui::PushFont(F.bold);
    bool r = ImGui::Button(label);
    ImGui::PopFont();
    if (primary) ImGui::PopStyleColor(5);
    if (!enabled) ImGui::EndDisabled();
    return r && enabled;
}
static bool Toggle(const char* label, bool on) {
    if (on) { ImGui::PushStyleColor(ImGuiCol_Button, V4(ACC)); ImGui::PushStyleColor(ImGuiCol_ButtonHovered, V4(0xffa04f)); ImGui::PushStyleColor(ImGuiCol_Text, V4(0x1d0d00)); ImGui::PushStyleColor(ImGuiCol_Border, V4(ACC)); ImGui::PushFont(F.bold); }
    else { ImGui::PushStyleColor(ImGuiCol_Border, V4(0x3a4685)); ImGui::PushStyleColor(ImGuiCol_Text, V4(0xcdd6ff)); }
    bool r = ImGui::Button(label);
    if (on) { ImGui::PopFont(); ImGui::PopStyleColor(4); } else ImGui::PopStyleColor(2);
    return r;
}
// A round play / stop button drawn with shapes (the fonts have no ▶ glyph).
bool PlayButton(const char* id, bool playing, float size) {
    if (size <= 0) size = S(36);
    ImVec2 p = ImGui::GetCursorScreenPos();
    bool r = ImGui::InvisibleButton(id, ImVec2(size, size));
    ImDrawList* dl = ImGui::GetWindowDrawList();
    bool hov = ImGui::IsItemHovered();
    ImVec2 c(p.x + size / 2, p.y + size / 2); float k = size * 0.22f;
    if (hov) dl->AddCircleFilled(c, size * 0.48f, C(0x1f2a6a));
    if (playing) dl->AddRectFilled(ImVec2(c.x - k * 0.85f, c.y - k * 0.85f), ImVec2(c.x + k * 0.85f, c.y + k * 0.85f), C(RED), S(2));
    else dl->AddTriangleFilled(ImVec2(c.x - k * 0.7f, c.y - k), ImVec2(c.x - k * 0.7f, c.y + k), ImVec2(c.x + k, c.y), C(ACC));
    return r;
}
// Number fields keep what's typed until editing ends (Enter, Tab or clicking away), then report the new value.
static std::map<ImGuiID, double> pendNum;
bool NumField(const char* id, int& value, bool steps) {
    ImGuiID gid = ImGui::GetID(id); auto f = pendNum.find(gid); int v = f != pendNum.end() ? (int)f->second : value;
    if (ImGui::InputInt(id, &v, steps ? 1 : 0, steps ? 10 : 0)) { pendNum[gid] = v; if (steps && !ImGui::IsItemActive()) { value = v; pendNum.erase(gid); return true; } }
    if (ImGui::IsItemDeactivatedAfterEdit()) { auto g = pendNum.find(gid); if (g != pendNum.end()) { value = (int)g->second; pendNum.erase(g); return true; } }
    if (!ImGui::IsItemActive() && !ImGui::IsItemDeactivated()) pendNum.erase(gid);
    return false;
}
bool NumFieldF(const char* id, float& value, const char* fmt, float step) {
    ImGuiID gid = ImGui::GetID(id); auto f = pendNum.find(gid); float v = f != pendNum.end() ? (float)f->second : value;
    if (ImGui::InputFloat(id, &v, step, step * 10, fmt)) { pendNum[gid] = v; if (step > 0 && !ImGui::IsItemActive()) { value = v; pendNum.erase(gid); return true; } }
    if (ImGui::IsItemDeactivatedAfterEdit()) { auto g = pendNum.find(gid); if (g != pendNum.end()) { value = (float)g->second; pendNum.erase(g); return true; } }
    if (!ImGui::IsItemActive() && !ImGui::IsItemDeactivated()) pendNum.erase(gid);
    return false;
}
void Tag(const char* text, unsigned col) {
    ImVec2 ts = ImGui::CalcTextSize(text); ImVec2 p = ImGui::GetCursorScreenPos(); float padx = S(9), pady = S(2);
    ImGui::GetWindowDrawList()->AddRectFilled(p, ImVec2(p.x + ts.x + 2 * padx, p.y + ts.y + 2 * pady), C(col), S(99));
    ImGui::GetWindowDrawList()->AddText(ImVec2(p.x + padx, p.y + pady), C(0x10132b), text);
    ImGui::Dummy(ImVec2(ts.x + 2 * padx, ts.y + 2 * pady));
}
void Muted(const char* fmt, ...) {
    char b[2048]; va_list a; va_start(a, fmt); vsnprintf(b, sizeof b, fmt, a); va_end(a);
    ImGui::PushFont(F.small); ImGui::PushStyleColor(ImGuiCol_Text, V4(MUTE)); ImGui::TextWrapped("%s", b); ImGui::PopStyleColor(); ImGui::PopFont();
}
void Warn(const std::string& text) {
    ImGui::PushStyleColor(ImGuiCol_ChildBg, V4(0x3a1016)); ImGui::PushStyleColor(ImGuiCol_Border, V4(RED)); ImGui::PushStyleVar(ImGuiStyleVar_ChildRounding, S(10));
    ImGui::BeginChild(ImGui::GetID(text.c_str()), ImVec2(0, 0), ImGuiChildFlags_Borders | ImGuiChildFlags_AutoResizeY | ImGuiChildFlags_AlwaysUseWindowPadding);
    ImGui::TextWrapped("%s", text.c_str());
    ImGui::EndChild(); ImGui::PopStyleVar(); ImGui::PopStyleColor(2);
}
static void BoldText(const char* t) { ImGui::PushFont(F.bold); ImGui::TextUnformatted(t); ImGui::PopFont(); }
static void dashLine(ImDrawList* dl, ImVec2 a, ImVec2 b, float dash, float gap, ImU32 col, float th) {
    float L = std::hypot(b.x - a.x, b.y - a.y); if (L < 1e-3f) return; float dx = (b.x - a.x) / L, dy = (b.y - a.y) / L;
    for (float t = 0; t < L; t += dash + gap) { float e = std::min(L, t + dash); dl->AddLine(ImVec2(a.x + dx * t, a.y + dy * t), ImVec2(a.x + dx * e, a.y + dy * e), col, th); }
}
static void dashCircle(ImDrawList* dl, ImVec2 c, float r, float dash, float gap, ImU32 col, float th) {
    float L = 2 * (float)M_PI * r; if (L < 1) return;
    for (float t = 0; t < L; t += dash + gap) {
        float a0 = t / r, a1 = std::min(L, t + dash) / r; int n = std::max(2, (int)((a1 - a0) * r / 3));
        for (int k = 0; k < n; k++) { float u = a0 + (a1 - a0) * k / n, v = a0 + (a1 - a0) * (k + 1) / n; dl->AddLine(ImVec2(c.x + std::cos(u) * r, c.y + std::sin(u) * r), ImVec2(c.x + std::cos(v) * r, c.y + std::sin(v) * r), col, th); }
    }
}
// Opens a box (selection, edits): a bordered child that grows with its contents.
static void BeginBox(const char* id, unsigned bg, unsigned border, bool dashed = false) {
    ImGui::PushStyleColor(ImGuiCol_ChildBg, V4(bg, dashed ? 0.f : 1.f)); ImGui::PushStyleColor(ImGuiCol_Border, V4(border, dashed ? 0.f : 1.f));
    ImGui::BeginChild(id, ImVec2(0, 0), ImGuiChildFlags_Borders | ImGuiChildFlags_AutoResizeY | ImGuiChildFlags_AlwaysUseWindowPadding);
}
static void EndBox(bool dashed = false) {
    ImGui::EndChild(); ImGui::PopStyleColor(2);
    if (dashed) { ImVec2 a = ImGui::GetItemRectMin(), b = ImGui::GetItemRectMax(); ImDrawList* dl = ImGui::GetWindowDrawList();
        dashLine(dl, a, ImVec2(b.x, a.y), 5, 4, C(LINE), 1); dashLine(dl, ImVec2(b.x, a.y), b, 5, 4, C(LINE), 1); dashLine(dl, b, ImVec2(a.x, b.y), 5, 4, C(LINE), 1); dashLine(dl, ImVec2(a.x, b.y), a, 5, 4, C(LINE), 1); }
}

// ---------- ROM ----------
bool openRom(const std::string& path, std::string& err) {
    std::vector<uint8_t> b;
    if (!readFile(path, b)) { err = "Couldn't read that file."; return false; }
    try { loadRom(std::move(b)); }
    catch (std::exception& e) { err = e.what(); return false; }
    settingSet("rom", path);
    loadEdits();
    std::string want = settingGet("level"); if (want.empty()) want = "0BE1E00";
    int idx = 0; for (size_t i = 0; i < D.size(); i++) if (D[i].L->pack == want) idx = (int)i;
    romOk = !D.empty(); gateMsg.clear();
    if (romOk) pickLevel(idx);
    return romOk;
}
void pickLevel(int idx) {
    if (idx < 0 || idx >= (int)D.size()) return;
    cur = idx; picked = -1; clearSel(); settingSet("level", D[idx].L->pack);
    needFit = true; reset3d();
}
static EdLevel& Lv() { return D[cur]; }

// ---------- 2D map ----------
static const Map2D* mesh2() { return map2d(Lv().L->map); }   // framing (an edited map keeps the original one)
static ImVec2 W2P(double x, double z) { const Map2D* m = mesh2(); double k = m->w / (m->x1 - m->x0); return ImVec2(mapPos.x + (float)(((x - m->x0) * k) * view.s + view.tx), mapPos.y + (float)(((z - m->z0) * k) * view.s + view.ty)); }
static void P2W(ImVec2 p, int& x, int& z) { const Map2D* m = mesh2(); double k = m->w / (m->x1 - m->x0); x = (int)jsRound((p.x - mapPos.x - view.tx) / view.s / k + m->x0); z = (int)jsRound((p.y - mapPos.y - view.ty) / view.s / k + m->z0); }
static void zoomAt(float cx, float cy, float ns);
bool overMapArea(float x, float y) { return x >= mapPos.x && y >= mapPos.y && x < mapPos.x + mapSize.x && y < mapPos.y + mapSize.y; }
// two fingers on the map: pinch to zoom, move to pan (2D) or to turn and tilt (3D)
void gesture2(float cx, float cy, float dx, float dy, float scale) {
    if (!romOk || !overMapArea(cx, cy)) return;
    if (mode3d) { gesture3d(cx - mapPos.x, cy - mapPos.y, dx, dy, scale); return; }
    if (!mesh2()) return;
    zoomAt(cx - mapPos.x, cy - mapPos.y, view.s * scale); view.tx += dx; view.ty += dy;
}
ImVec2 worldToScreen2d(double x, double z) { return mesh2() ? W2P(x, z) : ImVec2(0, 0); }   // for the automated tests
void fit2d() { const Map2D* m = mesh2(); if (!m || mapSize.x < 10) return; float s = std::min(mapSize.x / m->w, mapSize.y / m->h) * 0.95f; view = {s, (mapSize.x - m->w * s) / 2, (mapSize.y - m->h * s) / 2}; }
static void zoomAt(float cx, float cy, float ns) { ns = std::max(0.1f, std::min(40.0f, ns)); view.tx = cx - (cx - view.tx) * ns / view.s; view.ty = cy - (cy - view.ty) * ns / view.s; view.s = ns; }
static int hit(ImVec2 p, float maxd) {
    int best = -1; float bd = maxd;
    for (auto& q : Lv().pl) { if (hideCat.count(cat(q))) continue; ImVec2 a = W2P(q.x, q.z); float d = std::hypot(a.x - p.x, a.y - p.y); if (d < bd) { bd = d; best = q.i; } }
    return best;
}
static void syncAdd(EdLevel& l, const EPl& p) { if (p.added >= 0 && p.added < (int)l.adds.size()) { auto& a = l.adds[p.added]; a.x = p.x; a.y = p.y; a.z = p.z; a.ry = p.ry; } }

#include "scenery_ui.inc"

static struct { int drag = -1; bool pan = false; float moved = 0; ImVec2 last; bool down = false; } M2;
static void drawMap2d() {
    EdLevel& l = Lv(); const Map2D* m = mesh2();
    ImDrawList* dl = ImGui::GetWindowDrawList();
    dl->AddRectFilled(mapPos, ImVec2(mapPos.x + mapSize.x, mapPos.y + mapSize.y), C(0x050816));
    if (!m) { dl->AddText(ImVec2(mapPos.x + S(20), mapPos.y + S(20)), C(MUTE), "This level has no map to show."); return; }
    static std::map<unsigned, std::pair<float, float>> texUV;
    // the picture: redrawn after scenery edits (not while a piece is being dragged)
    if (!(D2.on && D2.kind == SEL_PIECE)) { const SceneryEdits* E = scGeo(l.L->map); std::string key = E ? E->geoKey() : "";
      if (l.mapTex && l.mapTexKey != key) { GLuint t = l.mapTex; glDeleteTextures(1, &t); texUV.erase(l.mapTex); l.mapTex = 0; }
      l.mapTexKey = key; }
    if (!l.mapTex) { const Map2D* pic = map2d(l.L->map, scGeo(l.L->map)); if (!pic) pic = m; float us, vs; l.mapTex = glTexture(pic->rgba.data(), pic->w, pic->h, 2, 2, false, us, vs); texUV[l.mapTex] = {us, vs}; }
    if (needFit) { fit2d(); needFit = false; }
    dl->PushClipRect(mapPos, ImVec2(mapPos.x + mapSize.x, mapPos.y + mapSize.y), true);
    ImVec2 a(mapPos.x + view.tx, mapPos.y + view.ty), b(a.x + m->w * view.s, a.y + m->h * view.s);
    dl->AddImage((ImTextureID)(intptr_t)l.mapTex, a, b, ImVec2(0, 0), ImVec2(texUV[l.mapTex].first, texUV[l.mapTex].second));
    if (showBx || (editing && pm == PM::Box)) drawBoxes2d(dl);
    drawScenery2d(dl);
    if (editing && showPl) {
        float k = (float)(m->w / (m->x1 - m->x0)) * view.s;
        for (int ei : l.ethan) { ImVec2 c = W2P(l.pl[ei].x, l.pl[ei].z); dl->AddCircleFilled(c, NEAR_DIST * k, C(RED, 20), 64); dashCircle(dl, c, NEAR_DIST * k, 6, 5, C(RED, 192), 2); }
    }
    if (showPl) {
        drawNamed2d(dl);
        float rad = std::max(6.f, std::min(13.f, 5 + view.s * 4)) * uiScale;
        std::vector<const EPl*> order; for (auto& p : l.pl) order.push_back(&p);
        std::stable_sort(order.begin(), order.end(), [](const EPl* x, const EPl* y) { return (cat(*x) == "Marker") < (cat(*y) == "Marker"); });
        std::reverse(order.begin(), order.end());
        for (const EPl* pp : order) {
            const EPl& p = *pp; if (hideCat.count(cat(p))) continue;
            ImVec2 c = W2P(p.x, p.z); float ang = p.ry * (float)M_PI / 180; bool sel = picked == p.i && !app::sel.kind;
            if (c.x < mapPos.x - 60 || c.y < mapPos.y - 60 || c.x > mapPos.x + mapSize.x + 60 || c.y > mapPos.y + mapSize.y + 60) continue;
            if (changed(p)) { ImVec2 o = W2P(p.ox, p.oz); dashLine(dl, o, c, 4, 4, C(0xffffff, 176), 1.5f); dl->AddCircle(o, 3, C(0xffffff, 176), 12, 1.5f); dashCircle(dl, c, rad + 5, 4, 4, C(0xffffff, 176), 1.5f); }
            dl->AddLine(c, ImVec2(c.x + std::sin(ang) * rad * 2.2f, c.y + std::cos(ang) * rad * 2.2f), C(0xffffff, 192), 3 * uiScale);
            bool gone = isDel(l, p); int alpha = gone ? 115 : 255;
            if (p.added >= 0) dashCircle(dl, c, rad + 5, 3, 3, C(0xffffff), 2);
            float r = sel ? rad + 3 : rad;
            dl->AddCircleFilled(c, r, sel ? C(0xffffff, alpha) : C(catColor(cat(p)), alpha), 24);
            dl->AddCircle(c, r, C(0x1d0d00, alpha), 24, 2);
            std::string t = p.added >= 0 ? "+" : std::to_string(p.i); float fs = 12 * uiScale; ImVec2 ts = F.bold->CalcTextSizeA(fs, 1e9f, 0, t.c_str());
            dl->AddText(F.bold, fs, ImVec2(c.x - ts.x / 2, c.y - ts.y / 2), C(0x1d0d00, alpha), t.c_str());
            if (gone) { dl->AddLine(ImVec2(c.x - rad, c.y - rad), ImVec2(c.x + rad, c.y + rad), C(RED), 3); dl->AddLine(ImVec2(c.x + rad, c.y - rad), ImVec2(c.x - rad, c.y + rad), C(RED), 3); }
        }
    }
    dl->PopClipRect();
}
static void input2d() {
    ImGuiIO& io = ImGui::GetIO(); EdLevel& l = Lv();
    if (!mesh2()) return;
    bool hov = ImGui::IsItemHovered(), act = ImGui::IsItemActive();
    if (ImGui::IsItemActivated()) {
        M2.down = true; M2.moved = 0; M2.last = io.MousePos; M2.drag = -1; D2.on = false;
        if (editing) {
            if (pm == PM::Obj && showPl) { int h = hit(io.MousePos, 26 * uiScale); if (h >= 0) { M2.drag = h; clearSel(); picked = h; } }
            if (M2.drag < 0) startDrag2d(io.MousePos);
        }
    }
    if (act && M2.down) {
        ImVec2 d(io.MousePos.x - M2.last.x, io.MousePos.y - M2.last.y);
        if (M2.drag >= 0) {
            if (d.x || d.y) { M2.moved += 9; int x, z; P2W(io.MousePos, x, z); EPl& p = l.pl[M2.drag]; p.x = clamp16(x); p.z = clamp16(z); syncAdd(l, p); }
        } else if (D2.on) {
            if (d.x || d.y) { M2.moved += 9; double wx, wz; P2Wf(io.MousePos, wx, wz); moveDrag2(wx, wz); }
        } else { M2.moved += std::fabs(d.x) + std::fabs(d.y); view.tx += d.x; view.ty += d.y; }
        M2.last = io.MousePos;
    }
    if (ImGui::IsItemDeactivated() && M2.down) {
        M2.down = false;
        if (M2.drag >= 0) { if (M2.moved > 0) { saveEdits(); refresh3d(); } picked = M2.drag; M2.drag = -1; }
        else if (D2.on) { D2.on = false; endDrag2(); }
        else if (M2.moved < 8) tap2d(io.MousePos);
    }
    if (hov && io.MouseWheel != 0) zoomAt(io.MousePos.x - mapPos.x, io.MousePos.y - mapPos.y, view.s * std::exp(io.MouseWheel * 0.18f));
    if (hov) ImGui::SetMouseCursor(M2.drag >= 0 || D2.on ? ImGuiMouseCursor_Hand : (act ? ImGuiMouseCursor_ResizeAll : ImGuiMouseCursor_Arrow));
}
static void legend() {
    EdLevel& l = Lv(); std::map<std::string, int> n; for (auto& p : l.pl) n[cat(p)]++;
    float pad = S(8);
    ImGui::SetCursorScreenPos(ImVec2(mapPos.x + pad, mapPos.y + mapSize.y - S(44) - pad));
    ImVec2 bp = ImGui::GetCursorScreenPos();
    ImGui::GetWindowDrawList()->AddRectFilled(bp, ImVec2(mapPos.x + mapSize.x - pad, bp.y + S(44)), C(HEAD, 230), S(10));
    ImGui::SetCursorScreenPos(ImVec2(bp.x + S(6), bp.y + S(6)));
    ImGui::PushStyleVar(ImGuiStyleVar_FramePadding, ImVec2(S(8), S(6))); ImGui::PushStyleVar(ImGuiStyleVar_ItemSpacing, ImVec2(S(2), 0));
    ImGui::PushStyleColor(ImGuiCol_Button, ImVec4(0, 0, 0, 0)); ImGui::PushStyleColor(ImGuiCol_Border, ImVec4(0, 0, 0, 0));
    ImGui::PushFont(F.small);
    float right = mapPos.x + mapSize.x - pad - S(6);
    for (const char* k : CATS) {
        if (!n[k]) continue;
        bool shown = !hideCat.count(k);
        std::string lab = std::string("      ") + k + " " + std::to_string(n[k]);
        ImVec2 sz = ImGui::CalcTextSize(lab.c_str()); sz.x += S(16);
        if (ImGui::GetCursorScreenPos().x + sz.x > right) continue;
        ImVec2 p = ImGui::GetCursorScreenPos();
        ImGui::PushStyleColor(ImGuiCol_Text, V4(0xdfe5ff, shown ? 1.f : 0.38f));
        if (ImGui::Button((lab + "##lg").c_str())) { if (shown) hideCat.insert(k); else hideCat.erase(k); refresh3d(); }
        ImGui::PopStyleColor();
        ImDrawList* dl = ImGui::GetWindowDrawList(); float cy = p.y + ImGui::GetItemRectSize().y / 2;
        dl->AddCircleFilled(ImVec2(p.x + S(14), cy), S(6), C(catColor(k), shown ? 255 : 97)); dl->AddCircle(ImVec2(p.x + S(14), cy), S(6), C(0, 136), 0, 1.5f);
        if (!shown) dl->AddLine(ImVec2(p.x + S(26), cy), ImVec2(p.x + ImGui::GetItemRectSize().x - S(6), cy), C(0xdfe5ff, 97), 1);
        ImGui::SameLine();
    }
    ImGui::NewLine();
    ImGui::PopFont(); ImGui::PopStyleColor(2); ImGui::PopStyleVar(2);
}

// ---------- side panel ----------
static const char* SETNAME(const std::string& k) { return k == "body" ? "Body" : k == "item" ? "Held item" : k == "anim" ? "Starting animation" : k == "object" ? "Object type" : "Pickup type"; }
static void objChanged(int sel) { applyObjs(Lv()); picked = sel; saveEdits(); refresh3d(); }
static void settingRows(int sn) {
    EdLevel& l = Lv(); auto st = settings(*l.L, sn); if (st.empty()) return;
    for (auto& x : st) {
        int curv = curOp(l, sn, x.off, x.v);
        std::vector<std::pair<int, std::string>> opts;
        if (x.key == "object") for (auto& k : objectKinds(*l.L)) opts.push_back({k.v, k.name});
        else if (x.key == "pickup") for (int v = 0; v < 59; v++) opts.push_back({v, "Pickup " + std::to_string(v)});
        else { auto& cl = catalog(); auto& v = x.key == "body" ? cl.body : x.key == "item" ? cl.item : cl.anim;
            for (auto& e : v) opts.push_back({e.v, std::string(x.key == "anim" ? "Animation " : x.key == "item" ? "Item " : "Body ") + std::to_string(e.v) + " · " + latin1ToUtf8(e.who) + ", " + levelShortName(e.pack)}); }
        bool have = false; for (auto& o : opts) if (o.first == curv) have = true;
        if (!have) opts.insert(opts.begin(), {curv, std::to_string(curv)});
        ImGui::AlignTextToFramePadding(); ImGui::PushStyleColor(ImGuiCol_Text, V4(MUTE)); ImGui::TextUnformatted(SETNAME(x.key)); ImGui::PopStyleColor(); ImGui::SameLine(S(130));
        std::string prev; for (auto& o : opts) if (o.first == curv) prev = o.second;
        bool chg = curv != x.v;
        if (chg) { ImGui::PushStyleColor(ImGuiCol_FrameBg, V4(ACC)); ImGui::PushStyleColor(ImGuiCol_Text, V4(0x1d0d00)); }
        ImGui::SetNextItemWidth(-1);
        std::string id = "##set" + std::to_string(sn) + "_" + std::to_string(x.off);
        if (ImGui::BeginCombo(id.c_str(), prev.c_str(), ImGuiComboFlags_HeightLarge)) {
            if (chg) ImGui::PopStyleColor(2);
            for (auto& o : opts) if (ImGui::Selectable(o.second.c_str(), o.first == curv)) { setOp(l, sn, x.off, x.n, o.first, x.v); updateModels(l, sn); objChanged(picked); }
            ImGui::EndCombo();
            if (chg) { ImGui::PushStyleColor(ImGuiCol_FrameBg, V4(ACC)); ImGui::PushStyleColor(ImGuiCol_Text, V4(0x1d0d00)); }
        }
        if (chg) ImGui::PopStyleColor(2);
    }
}
static void copyFrom(const EPl& p, int from) {
    EdLevel& l = Lv(); const Map2D* m = mesh2(); double k = m ? m->w / (m->x1 - m->x0) : 1;
    extern double camDist3d(); double sh = std::min(600.0, std::max(150.0, jsRound(mode3d ? camDist3d() * 0.05 : 28 / (view.s * k))));
    int place = p.added >= 0 ? l.adds[p.added].place : p.i;
    l.adds.push_back({from, place, clamp16(p.x + sh), p.y, clamp16(p.z + sh), p.ry});
    objChanged(-1); picked = (int)l.pl.size() - 1; status = "Copy added next to it. Drag it where you want it.";
}
static void selectionPanel() {
    EdLevel& l = Lv();
    if (app::sel.kind) { sceneryPanel(); return; }
    if (picked < 0 || picked >= (int)l.pl.size()) {
        BeginBox("##sel", PANEL, LINE, true);
        ImGui::TextWrapped("%s", !editing ? "Click a marker on the map to see its position and heading." : pm == PM::Scen ? "Click a building, wall, fence or other piece of the map to select it. Then drag it, or type a position and turn. Hidden pieces show as red dashed outlines."
            : pm == PM::Box ? "Click a collision box (the walkable floor areas) to select it. Then drag it or its corners, or type new edges." : "Drag a marker or a map object (diamond) to move it, or click one to type exact values, copy it or delete it.");
        EndBox(true); return;
    }
    EPl& p = l.pl[picked];
    BeginBox("##sel", 0x2a1a0c, ACC);
    ImGui::PushFont(F.title); ImGui::Text("Placement %d", p.i); ImGui::PopFont(); ImGui::SameLine(); ImGui::SetCursorPosY(ImGui::GetCursorPosY() + S(4));
    Tag(latin1ToUtf8(p.label).c_str(), catColor(cat(p)));
    if (ImGui::BeginTable("##grid", 3, ImGuiTableFlags_SizingStretchSame)) {
        const char* K[6] = {"X", "Y (height)", "Z", "Heading", "Tilt X", "Tilt Z"};
        std::string Vv[6] = {std::to_string(p.x), std::to_string(p.y), std::to_string(p.z), std::to_string(p.ry) + "°", std::to_string(p.rx) + "°", std::to_string(p.rz) + "°"};
        for (int i = 0; i < 6; i++) { ImGui::TableNextColumn(); Muted("%s", K[i]); ImGui::TextUnformatted(Vv[i].c_str()); }
        ImGui::EndTable();
    }
    if (editing) {
        const char* K[4] = {"X", "Y (height)", "Z", "Heading °"}; int* P[4] = {&p.x, &p.y, &p.z, &p.ry};
        if (ImGui::BeginTable("##fields", 2, ImGuiTableFlags_SizingStretchSame)) {
            for (int i = 0; i < 4; i++) {
                ImGui::TableNextColumn(); Muted("%s", K[i]); ImGui::SetNextItemWidth(-1);
                int v = *P[i]; std::string id = std::string("##f") + std::to_string(i);
                if (NumField(id.c_str(), v)) { *P[i] = clamp16(v); syncAdd(l, p); saveEdits(); refresh3d(); }
            }
            ImGui::EndTable();
        }
        if (changed(p)) {
            if (Button("Undo this marker")) { p.x = p.ox; p.y = p.oy; p.z = p.oz; p.ry = p.ory; saveEdits(); refresh3d(); }
            Muted("Was %d, %d, %d, heading %d°", p.ox, p.oy, p.oz, p.ory);
        }
    }
    if (auto d = tooClose(l, p)) {
        char b[600]; snprintf(b, sizeof b, "Too close to Ethan's start (%d units). A guard this close can attack Ethan during the opening scene, and then the game never gives you control. Keep guards at least 1,200 units from the red circle's centre.", (int)jsRound(*d));
        Warn(b);
    }
    // objects that start here
    if (!editing) { if (isDel(l, p)) Muted("Deleted. Turn on Edit to restore it."); }
    else if (p.added >= 0) {
        Muted("Added object");
        ImGui::TextWrapped("%s", latin1ToUtf8(p.roles.empty() ? "" : p.roles[0]).c_str());
        int addIdx = p.added, from = l.adds[p.added].from;
        if (Button("Remove copy")) { l.adds.erase(l.adds.begin() + addIdx); objChanged(-1); EndBox(); return; }
        ImGui::SameLine(); if (Button("Copy again")) { copyFrom(p, from); EndBox(); return; }
    } else if (!p.objs.empty()) {
        Muted("Objects that start here");
        std::vector<int> objs = p.objs;
        for (int sn : objs) {
            const Script* sc = nullptr; for (auto& s : l.L->scripts) if (s.n == sn) sc = &s;
            bool del = l.dels.count(sn) > 0, cp = canCopy(*l.L, sn);
            ImGui::Separator();
            ImGui::PushFont(F.bold); ImGui::TextUnformatted(latin1ToUtf8(sc ? sc->label : "").c_str()); ImGui::PopFont(); ImGui::SameLine();
            Muted("script %d%s", sn, del ? ", deleted" : "");
            ImGui::PushID(sn);
            if (del) { if (Button("Restore")) { l.dels.erase(sn); objChanged(picked); ImGui::PopID(); EndBox(); return; } }
            else {
                if (cp) { if (Button("Copy")) { copyFrom(p, sn); ImGui::PopID(); EndBox(); return; } ImGui::SameLine(); }
                if (Button("Delete")) { l.dels.insert(sn); objChanged(picked); ImGui::PopID(); EndBox(); return; }
            }
            ImGui::SameLine(); if (Button("Script")) { ovl = Ovl::Code; ovlArg = sn; }
            ImGui::PopID();
            if (!del) settingRows(sn);
        }
    }
    if (!p.roles.empty()) {
        Muted("Used by");
        for (size_t i = 0; i < p.roles.size() && i < 12; i++) ImGui::BulletText("%s", latin1ToUtf8(p.roles[i]).c_str());
        if (p.roles.size() > 12) Muted("and %d more", (int)p.roles.size() - 12);
    } else Muted("No script places an object here by number.");
    EndBox();
}
static std::string plural(int n, const char* w) { return std::to_string(n) + " " + w + (n == 1 ? "" : "s"); }
static void editsPanel() {
    BeginBox("##edits", 0x0b1130, LINE);
    ImGui::PushFont(F.title); ImGui::TextUnformatted("Your edits"); ImGui::PopFont();
    int n = 0; std::vector<std::pair<std::string, std::string>> rows;
    for (auto& l : D) {
        int m = 0; for (auto& p : l.pl) if (changed(p)) m++;
        int a = (int)l.adds.size(), d = (int)l.dels.size(), o = opCount(l), t = textCount(l), be = (int)l.bx.e.size(), ba = (int)l.bx.a.size(), bd = (int)l.bx.d.size();
        if (!(m + a + d + o + t + be + ba + bd)) continue;
        std::vector<std::string> parts;
        if (m) parts.push_back(plural(m, "move")); if (a) parts.push_back(std::to_string(a) + (a == 1 ? " copy" : " copies") + " added");
        if (d) parts.push_back(std::to_string(d) + " deleted"); if (o) parts.push_back(plural(o, "script number") + " changed"); if (t) parts.push_back(plural(t, "text line") + " changed");
        if (be) parts.push_back(plural(be, "collision box") + " changed"); if (ba) parts.push_back(plural(ba, "collision box") + " added"); if (bd) parts.push_back(plural(bd, "collision box") + " deleted");
        std::string s; for (size_t i = 0; i < parts.size(); i++) s += (i ? ", " : "") + parts[i];
        rows.push_back({lvlName(l), s}); n += m + a + d + o + t + be + ba + bd;
    }
    for (auto& kv : SC) {
        int mv = 0, hd = 0; for (auto& e : kv.second.p) { if (e.second.hide) hd++; if (e.second.t.moved()) mv++; }
        int cp = (int)kv.second.c.size(), nm = (int)kv.second.n.size(); if (!(mv + hd + cp + nm)) continue;
        std::vector<std::string> parts; if (mv) parts.push_back(plural(mv, "piece") + " moved or turned"); if (hd) parts.push_back(plural(hd, "piece") + " hidden");
        if (cp) parts.push_back(plural(cp, "piece") + " copied"); if (nm) parts.push_back(plural(nm, "map object") + " moved");
        std::string names; for (auto& l : D) if (l.L->map == kv.first) { std::string mm, nn; for (auto& g : missions()) for (auto& lv : g.levels) if (lv.first == l.L->pack) nn = lv.second; if (!nn.empty()) names += (names.empty() ? "" : ", ") + nn; }
        std::string s; for (size_t i = 0; i < parts.size(); i++) s += (i ? ", " : "") + parts[i];
        rows.push_back({"Scenery of map " + std::to_string(kv.first) + (names.empty() ? "" : " (" + names + ")"), s}); n += mv + hd + cp + nm;
    }
    SndCount sc = edCount(); int sn = sc.r + sc.c + sc.f;
    if (sn) { std::vector<std::string> parts; if (sc.r) parts.push_back(plural(sc.r, "sound") + " replaced"); if (sc.c) parts.push_back(plural(sc.c, "sound") + " changed"); if (sc.f) parts.push_back(plural(sc.f, "effect") + " changed");
        std::string s; for (size_t i = 0; i < parts.size(); i++) s += (i ? ", " : "") + parts[i]; rows.push_back({"Sounds", s}); n += sn; }
    if (n) for (auto& r : rows) ImGui::BulletText("%s: %s", r.first.c_str(), r.second.c_str());
    else Muted("None yet. Turn on Edit, then drag markers or type new values. Click a guard or object to copy or delete it.");
    for (auto& l : D) { int c = 0; for (auto& p : l.pl) if (tooClose(l, p)) c++;
        if (c) Warn(lvlName(l) + ": " + std::to_string(c) + " guard" + (c > 1 ? "s" : "") + " inside the red circle around Ethan's start. The opening scene may freeze with no control."); }
#ifdef __ANDROID__
    if (Button("Send to MI64 Recomp", true)) {   // straight into the game app on this phone
        std::string t = patchText(), path = configDir() + "/level_edits.txt";
        status = writeFile(path, t.data(), t.size()) ? sendEditsToGame(path) : "Couldn't write the edits.";
    }
    ImGui::SameLine();
    if (Button("Save edits file")) {
#else
    if (Button("Save edits file", true)) {
#endif
        std::string path = saveFileDialog("Save edits file", "level_edits.txt", "Text files", "*.txt");
        if (!path.empty()) { std::string t = patchText(); status = writeFile(path, t.data(), t.size()) ? "Saved as " + path + "." : "Couldn't save " + path + "."; }
    }
    auto next = [](const char* l) { ImGui::SameLine(); if (ImGui::GetContentRegionAvail().x < ImGui::CalcTextSize(l).x + S(40)) ImGui::NewLine(); };   // wrap buttons in a narrow panel
    next("Copy as text"); if (Button("Copy as text")) { setClipboard(patchText()); status = "Copied."; }
    next("Undo all");
    if (Button("Undo all", false, n > 0)) {
        bool go = true;
        if (sc.r) { const SDL_MessageBoxButtonData bt[] = {{SDL_MESSAGEBOX_BUTTON_RETURNKEY_DEFAULT, 1, "Undo all"}, {SDL_MESSAGEBOX_BUTTON_ESCAPEKEY_DEFAULT, 0, "Cancel"}};
            SDL_MessageBoxData md{SDL_MESSAGEBOX_WARNING, SDL_GL_GetCurrentWindow(), "MI64 Level Editor", "Undo all edits, including the sounds you replaced?", 2, bt, nullptr}; int r = 0; SDL_ShowMessageBox(&md, &r); go = r == 1; }
        if (go) { undoAll(); refresh3d(); status = "All edits undone."; }
    }
    if (!status.empty()) { ImGui::PushFont(F.bold); ImGui::TextWrapped("%s", status.c_str()); ImGui::PopFont(); }
#ifdef __ANDROID__
    Muted("Send to MI64 Recomp hands your edits straight to the game app on this phone. Save edits file saves level_edits.txt anywhere you choose, to share or keep. Edits take effect the next time that level loads. To go back to the original levels, undo all and send again.");
    if (false)
#endif
    Muted("Save edits file writes level_edits.txt. Copy it to your phone (USB cable, Quick Share or email to yourself), open it there and choose MI64 Recomp. Edits take effect the next time that level loads. To go back to the original levels, undo all and save again.");
    Muted("Moving a marker moves everything listed under \"Used by\". Guards still react normally, so putting Ethan in view of one can fail the mission straight away. Copies and deletes need MI64 Recomp 1.0.3 or later; sound edits need 1.0.6 or later and take effect when the game starts. Scenery changes apply to every level drawn on that map. Deleting something a mission objective needs (a door, a contact) can make the mission impossible to finish.");
    EndBox();
}
static void aside() {
    EdLevel& l = Lv();
    ImGui::PushFont(F.title); ImGui::TextWrapped("%s", lvlName(l).c_str()); ImGui::PopFont();
    const Map2D* m = mesh2();
    Muted("Level pack %s · map model %d · %d triangles", l.L->pack.c_str(), l.L->map, m ? m->tris : 0);
    // stats
    int vals[3] = {(int)l.pl.size(), (int)l.L->boxes.size(), (int)l.L->objectives.size()}; const char* names[3] = {"placements", "collision boxes", "objectives"};
    for (int i = 0; i < 3; i++) {
        ImGui::BeginGroup(); ImGui::PushFont(F.title); ImGui::PushStyleColor(ImGuiCol_Text, V4(ACC)); ImGui::Text("%d", vals[i]); ImGui::PopStyleColor(); ImGui::PopFont(); Muted("%s", names[i]); ImGui::EndGroup();
        if (i < 2) ImGui::SameLine(0, S(22));
    }
    ImGui::Spacing();
    selectionPanel();
    ImGui::Spacing();
    editsPanel();
    ImGui::Spacing();
    Muted("Objectives");
    if (l.L->objectives.empty()) Muted("None in this pack");
    for (size_t i = 0; i < l.L->objectives.size(); i++) ImGui::TextWrapped("%d. %s", (int)i + 1, latin1ToUtf8(l.L->objectives[i]).c_str());
    ImGui::Spacing(); ImGui::Separator();
    Muted("Labels come from the level scripts: each object's script creates it with a class (character, prop, item, zone) and moves it to a placement. A script's first placement is its spawn; later ones are places it moves to (waypoints). Markers no script places by number are used by mission logic in other ways. \"Object #n\" and \"Item #n\" are kinds not yet named. Everything shown is read from your ROM on this computer.");
}

// ---------- header ----------
// a phone-sized window: no description, a one-line header that wraps its buttons, and a side panel that can be hidden
static bool compact = false, showAside = true;
static float headerRight = 0;
static void flow(const char* label) {   // next button on this line if it fits, else on a new one
    float bw = ImGui::CalcTextSize(label).x + ImGui::GetStyle().FramePadding.x * 2 + S(8);
    ImGui::SameLine(); if (ImGui::GetCursorScreenPos().x + bw > headerRight) ImGui::NewLine();
}
static void header(float w) {
    ImDrawList* dl = ImGui::GetWindowDrawList(); ImVec2 p0 = ImGui::GetCursorScreenPos();
    ImGui::SetCursorScreenPos(ImVec2(p0.x + S(compact ? 12 : 24), p0.y + S(compact ? 8 : 14)));
    headerRight = w - S(12);
    ImGui::BeginGroup();
    if (!compact) {
    ImGui::PushFont(F.big); ImGui::TextUnformatted("MI64 Level Editor"); ImGui::PopFont();
    ImGui::PushTextWrapPos(w - S(24)); ImGui::PushStyleColor(ImGuiCol_Text, V4(0xb9c3f0));
    ImGui::TextWrapped("Reads the levels from your own Mission: Impossible (USA) ROM, on this computer. Drag to pan, scroll to zoom, click a marker. Turn on Edit to move markers, copy or delete guards and objects, and change their body, weapon or type; switch the edit bar to Scenery to move, turn, hide or copy buildings, walls and other map pieces, or to Collision to change the walkable floor areas. Scripts shows each level script as code you can change; Text edits dialogue and objectives. Sounds plays the game's sound effects and music instruments and lets you replace them with your own. 3D shows the map in 3D: drag to move, scroll to zoom, right-drag to turn and tilt.");
    ImGui::PopStyleColor(); ImGui::PopTextWrapPos();
    }
    // level list grouped by mission
    ImGui::SetNextItemWidth(compact ? std::min(S(300), w * 0.3f) : std::min(S(420), w * 0.4f));
    if (ImGui::BeginCombo("##lvl", label(Lv()).c_str(), ImGuiComboFlags_HeightLargest)) {
        std::set<std::string> used;
        for (auto& g : missions()) {
            ImGui::PushFont(F.bold); ImGui::TextDisabled("%s", g.name.c_str()); ImGui::PopFont();
            for (auto& lv : g.levels) for (size_t i = 0; i < D.size(); i++) if (D[i].L->pack == lv.first) {
                used.insert(lv.first); ImGui::Indent(S(10));
                if (ImGui::Selectable((lv.second + "##" + lv.first).c_str(), (int)i == cur)) pickLevel((int)i);
                ImGui::Unindent(S(10));
            }
        }
        std::vector<int> rest; for (size_t i = 0; i < D.size(); i++) if (!used.count(D[i].L->pack)) rest.push_back((int)i);
        std::sort(rest.begin(), rest.end(), [](int a, int b) { return D[a].L->map < D[b].L->map; });
        if (!rest.empty()) { ImGui::PushFont(F.bold); ImGui::TextDisabled("Other cutscenes"); ImGui::PopFont();
            for (int i : rest) { ImGui::Indent(S(10)); if (ImGui::Selectable((label(D[i]) + "##" + D[i].L->pack).c_str(), i == cur)) pickLevel(i); ImGui::Unindent(S(10)); } }
        ImGui::EndCombo();
    }
    flow("Placements"); if (Toggle("Placements", showPl)) { showPl = !showPl; refresh3d(); }
    flow("Collision"); if (Toggle("Collision", showBx)) { showBx = !showBx; refresh3d(); }
    flow("Fit"); if (Toggle("Fit", false)) { if (mode3d) fit3d(); else fit2d(); }
    flow("Edit"); if (Toggle("Edit", editing)) { editing = !editing; if (editing && !showPl) showPl = true; }
    flow("3D"); if (Toggle("3D", mode3d)) { mode3d = !mode3d; if (mode3d) refresh3d(); }
    if (mode3d) { flow("Models"); if (Toggle("Models", showModels)) { showModels = !showModels; refresh3d(); } }
    flow("Scripts"); if (Toggle("Scripts", false)) ovl = Ovl::Scripts;
    flow("Text"); if (Toggle("Text", false)) ovl = Ovl::Text;
    flow("Sounds"); if (Toggle("Sounds", false)) openSounds();
    if (compact) { flow("Panel"); if (Toggle("Panel", showAside)) showAside = !showAside; }
    ImGui::EndGroup();
    float h = ImGui::GetItemRectMax().y - p0.y + S(compact ? 8 : 14);
    (void)dl;
    ImGui::SetCursorScreenPos(ImVec2(p0.x, p0.y + h));
}

// ---------- overlays: scripts, code view, text ----------
static int goLabel = -1;
void ovlHeader(const std::string& title, const std::string& info, const std::function<void()>& buttons) {
    ImGui::PushFont(F.title); ImGui::TextUnformatted(title.c_str()); ImGui::PopFont();
    ImGui::SameLine();
    static std::map<std::string, float> widths;   // right-aligned buttons, measured on the previous frame
    float bw = widths.count(title) ? widths[title] : S(300);
    ImGui::SetCursorPosX(std::max(ImGui::GetCursorPosX() + S(10), ImGui::GetCursorPosX() + ImGui::GetContentRegionAvail().x - bw));
    ImGui::BeginGroup(); if (buttons) { buttons(); ImGui::SameLine(); } if (Button("Close")) { ovl = Ovl::None; stopSound(); } ImGui::EndGroup();
    widths[title] = ImGui::GetItemRectSize().x;
    if (!info.empty()) Muted("%s", info.c_str());
}
static const char* CLSN(std::optional<int> c) { if (!c) return nullptr; switch (*c) { case 0: return "Character"; case 1: return "Object"; case 2: return "Pickup"; case 3: return "Logic"; case 4: return "Trigger zone"; } return nullptr; }
static void scriptsBody() {
    EdLevel& l = Lv();
    ovlHeader("Scripts · " + label(l), "Every script in this level. Guards, characters and objects each run one; logic scripts drive the mission. Click one to see its code.", nullptr);
    ImGui::BeginChild("##sl", ImVec2(0, 0), ImGuiChildFlags_None);
    for (auto& s : l.L->scripts) {
        int o = 0; auto f = l.ops.find(s.n); if (f != l.ops.end()) o = (int)f->second.size(); bool dl = l.dels.count(s.n) > 0;
        std::string lab = !s.label.empty() ? latin1ToUtf8(s.label) : (CLSN(s.cls) ? CLSN(s.cls) : "Script");
        ImGui::PushID(s.n);
        ImVec2 p = ImGui::GetCursorScreenPos();
        if (ImGui::Selectable("##row", false, 0, ImVec2(0, S(40)))) { ovl = Ovl::Code; ovlArg = s.n; goLabel = -1; }
        ImGui::SetCursorScreenPos(ImVec2(p.x + S(8), p.y + S(10)));
        ImGui::PushFont(F.bold); ImGui::Text("%d", s.n); ImGui::PopFont(); ImGui::SameLine(S(80));
        ImGui::TextUnformatted(lab.c_str()); ImGui::SameLine();
        ImGui::TextDisabled("%s · %s bytes", CLSN(s.cls) ? CLSN(s.cls) : "Other", std::to_string(s.size).c_str());
        if (o) { ImGui::SameLine(); ImGui::PushStyleColor(ImGuiCol_Text, V4(ACC)); ImGui::Text("%d changed", o); ImGui::PopStyleColor(); }
        if (dl) { ImGui::SameLine(); ImGui::TextDisabled("deleted"); }
        ImGui::SetCursorScreenPos(ImVec2(p.x, p.y + S(40) + ImGui::GetStyle().ItemSpacing.y));
        ImGui::GetWindowDrawList()->AddLine(ImVec2(p.x, p.y + S(40) + S(3)), ImVec2(p.x + ImGui::GetContentRegionAvail().x, p.y + S(40) + S(3)), C(LINE));
        ImGui::PopID();
    }
    ImGui::Dummy(ImVec2(0, 0));
    ImGui::EndChild();
}
static void codeBody() {
    EdLevel& l = Lv(); int k = ovlArg;
    const Script* sc = nullptr; for (auto& s : l.L->scripts) if (s.n == k) sc = &s;
    std::string t = "Script " + std::to_string(k); if (sc) { std::string lb = !sc->label.empty() ? latin1ToUtf8(sc->label) : (CLSN(sc->cls) ? CLSN(sc->cls) : ""); if (!lb.empty()) t += " · " + lb; }
    ovlHeader(t, "Orange boxes are numbers you can change; changed ones turn solid. Lines run top to bottom; \"goto\" jumps, and each L label is a place the game can start this script from. v-names are the script's own variables. Changing numbers can break a level, so test in the game; Reset puts this script back.",
        [&]() { if (Button("All scripts")) ovl = Ovl::Scripts; ImGui::SameLine(); if (Button("Reset script", false, l.ops.count(k) > 0)) { l.ops.erase(k); updateModels(l, k); applyObjs(l); saveEdits(); refresh3d(); } });
    Listing li = decompile(recordOf(*l.L, k), l.L);
    ImGui::BeginChild("##code", ImVec2(0, 0), ImGuiChildFlags_None, ImGuiWindowFlags_HorizontalScrollbar);
    if (!li.ok) { ImGui::TextUnformatted("This script has no code the editor can read."); ImGui::EndChild(); return; }
    ImGui::PushStyleVar(ImGuiStyleVar_ItemSpacing, ImVec2(0, S(4))); ImGui::PushStyleVar(ImGuiStyleVar_FramePadding, ImVec2(S(4), S(2)));
    for (auto& ln : li.lines) {
        if (ln.label) {
            ImGui::PushStyleColor(ImGuiCol_Text, V4(ACC)); ImGui::PushFont(F.bold); ImGui::Text("L%d:", ln.a); ImGui::PopFont(); ImGui::PopStyleColor();
            if (goLabel == ln.a) { ImGui::SetScrollHereY(0.3f); goLabel = -1; }
            continue;
        }
        ImGui::TextDisabled("%6d", ln.a); ImGui::SameLine(0, S(12));
        for (size_t ti = 0; ti < ln.toks.size(); ti++) {
            const Tok& tk = ln.toks[ti];
            if (tk.t == 's') { ImGui::TextUnformatted(latin1ToUtf8(tk.s).c_str()); ImGui::SameLine(0, 0); }
            else if (tk.t == 'v') { ImGui::PushStyleColor(ImGuiCol_Text, V4(BOX)); ImGui::TextUnformatted(tk.s.c_str()); ImGui::PopStyleColor(); ImGui::SameLine(0, 0); }
            else if (tk.t == 'c') { ImGui::PushStyleColor(ImGuiCol_Text, V4(0x3ec98a)); ImGui::TextUnformatted((" // " + latin1ToUtf8(tk.s)).c_str()); ImGui::PopStyleColor(); ImGui::SameLine(0, 0); }
            else if (tk.t == 'L') { ImGui::PushStyleColor(ImGuiCol_Text, V4(ACC)); std::string lb = "L" + std::to_string(tk.to); ImGui::TextUnformatted(lb.c_str()); ImGui::PopStyleColor();
                if (ImGui::IsItemHovered()) ImGui::SetMouseCursor(ImGuiMouseCursor_Hand); if (ImGui::IsItemClicked()) goLabel = tk.to; ImGui::SameLine(0, 0); }
            else if (tk.t == 'n') {
                int cv = curOp(l, k, tk.off, tk.v); bool chg = cv != tk.v;
                if (chg) { ImGui::PushStyleColor(ImGuiCol_FrameBg, V4(ACC)); ImGui::PushStyleColor(ImGuiCol_Text, V4(0x1d0d00)); }
                else { ImGui::PushStyleColor(ImGuiCol_FrameBg, V4(0x2a1a0c)); ImGui::PushStyleColor(ImGuiCol_Border, V4(ACC)); }
                std::string txt = std::to_string(cv); float w = std::max(S(46), ImGui::CalcTextSize(txt.c_str()).x + S(14));
                ImGui::SetNextItemWidth(w); int v = cv; std::string id = "##n" + std::to_string(tk.off);
                if (NumField(id.c_str(), v)) {
                    double vv = tk.n == 2 ? clamp16(v) : v; setOp(l, k, tk.off, tk.n, (int)vv, tk.v); updateModels(l, k); applyObjs(l); saveEdits(); refresh3d();
                }
                ImGui::PopStyleColor(2); ImGui::SameLine(0, 0);
            }
        }
        ImGui::NewLine();
    }
    ImGui::PopStyleVar(2);
    ImGui::EndChild();
}
static std::string lineMeta(const DlgLine& x, const std::string& curText) {
    std::set<int> ks; for (auto& r : x.refs) ks.insert(r.k);
    std::string used;
    if (!ks.empty()) { used = std::string("Used by script") + (ks.size() > 1 ? "s " : " "); int i = 0; for (int k : ks) { if (i == 8) { used += "…"; break; } used += (i ? ", " : "") + std::to_string(k); i++; } }
    else used = "Not used by any script the editor can see";
    int len = (int)cleanText(curText).size(); std::string fit;
    if (len <= x.len) fit = std::to_string(len) + " of " + std::to_string(x.len) + " characters, fits in place";
    else if (!x.refs.empty()) fit = std::to_string(len) + " characters, longer than the original " + std::to_string(x.len) + ": added to the end of the file";
    else fit = std::to_string(len) + " characters: only the first " + std::to_string(x.len) + " will show (this line can't grow)";
    return used + " · " + fit;
}
static std::map<std::string, std::string> textBuf;   // what's being typed, per field
static void textBody() {
    EdLevel& l = Lv(); auto O = objectives(*l.L); const Dialogue& Dl = dialogue(*l.L);
    ovlHeader("Text · " + label(l), "Objectives show on the mission screen; dialogue is what characters and the radio say. A $ starts a new line in the game. Only plain letters, numbers and punctuation show in the game.", nullptr);
    ImGui::BeginChild("##txt", ImVec2(0, 0));
    ImGui::PushFont(F.title); ImGui::TextUnformatted("Objectives"); ImGui::PopFont();
    if (O.empty()) Muted("This level has no objectives.");
    for (size_t i = 0; i < O.size(); i++) {
        auto f = l.obj.find((int)i); bool ch = f != l.obj.end(); std::string curT = ch ? f->second : O[i].text;
        std::string key = l.L->pack + "/o" + std::to_string(i); if (!textBuf.count(key)) textBuf[key] = latin1ToUtf8(curT);
        char buf[1024]; snprintf(buf, sizeof buf, "%s", textBuf[key].c_str());
        if (ch) ImGui::PushStyleColor(ImGuiCol_Border, V4(ACC));
        ImGui::SetNextItemWidth(-1);
        if (ImGui::InputText(("##obj" + std::to_string(i)).c_str(), buf, sizeof buf)) textBuf[key] = buf;
        if (ch) ImGui::PopStyleColor();
        if (ImGui::IsItemDeactivatedAfterEdit()) {
            std::string v = cleanText(utf8ToLatin1(buf));
            if (v == O[i].text) l.obj.erase((int)i); else l.obj[(int)i] = v;
            textBuf[key] = latin1ToUtf8(v); saveEdits();
        }
        Muted("Objective %d%s", (int)i + 1, ch ? (" · was: " + latin1ToUtf8(O[i].text)).c_str() : "");
        ImGui::Spacing();
    }
    ImGui::PushFont(F.title); ImGui::TextUnformatted("Dialogue"); ImGui::PopFont();
    if (Dl.lines.empty()) Muted("No dialogue in this level.");
    for (auto& x : Dl.lines) {
        auto f = l.dlg.find(x.off); bool ch = f != l.dlg.end(); std::string curT = ch ? f->second : x.text;
        std::string key = l.L->pack + "/d" + std::to_string(x.off); if (!textBuf.count(key)) textBuf[key] = latin1ToUtf8(curT);
        char buf[2048]; snprintf(buf, sizeof buf, "%s", textBuf[key].c_str());
        if (ch) ImGui::PushStyleColor(ImGuiCol_Border, V4(ACC));
        if (ImGui::InputTextMultiline(("##dlg" + std::to_string(x.off)).c_str(), buf, sizeof buf, ImVec2(-1, ImGui::GetTextLineHeight() * 2.6f + S(12)))) textBuf[key] = buf;
        if (ch) ImGui::PopStyleColor();
        if (ImGui::IsItemDeactivatedAfterEdit()) {
            std::string v = cleanText(utf8ToLatin1(buf));
            if (v == x.text) l.dlg.erase(x.off); else l.dlg[x.off] = v;
            textBuf[key] = latin1ToUtf8(v); saveEdits();
        }
        Muted("%s", lineMeta(x, utf8ToLatin1(textBuf[key])).c_str());
        ImGui::Spacing();
    }
    ImGui::EndChild();
}
static void overlay(float w, float h) {
    if (ovl == Ovl::None) return;
    float ow = std::min(S(1000), w), ox = (w - ow) / 2;
    ImGui::SetNextWindowPos(ImVec2(ox, 0)); ImGui::SetNextWindowSize(ImVec2(ow, h));
    ImGui::SetNextWindowFocus();
    ImGui::Begin("##ovl", nullptr, ImGuiWindowFlags_NoDecoration | ImGuiWindowFlags_NoMove | ImGuiWindowFlags_NoSavedSettings | ImGuiWindowFlags_NoScrollbar);
    if (ovl == Ovl::Scripts) scriptsBody();
    else if (ovl == Ovl::Code) codeBody();
    else if (ovl == Ovl::Text) textBody();
    else drawSoundsBody();
    if (ImGui::IsKeyPressed(ImGuiKey_Escape) && !ImGui::IsAnyItemActive()) { ovl = Ovl::None; stopSound(); }
    ImGui::End();
}

// ---------- ROM gate ----------
static void gate(float w, float h) {
    ImGui::SetNextWindowPos(ImVec2(0, 0)); ImGui::SetNextWindowSize(ImVec2(w, h));
    ImGui::PushStyleColor(ImGuiCol_WindowBg, V4(BG));
    ImGui::Begin("##gate", nullptr, ImGuiWindowFlags_NoDecoration | ImGuiWindowFlags_NoMove | ImGuiWindowFlags_NoSavedSettings);
    float cw = std::min(S(540), w - S(48));
    ImGui::SetCursorPos(ImVec2((w - cw) / 2, std::max(S(24), h / 2 - S(190))));
    ImGui::BeginGroup(); ImGui::PushTextWrapPos(ImGui::GetCursorPosX() + cw);
    ImGui::PushFont(F.big); ImGui::TextUnformatted("MI64 Level Editor"); ImGui::PopFont();
    ImGui::PushStyleColor(ImGuiCol_Text, V4(0xb9c3f0));
#ifdef __ANDROID__
    ImGui::TextWrapped("Open your Mission: Impossible (USA) N64 ROM. The editor reads every level, map, texture, model and sound from it, right here on your phone. No game data comes with the app.");
#else
    ImGui::TextWrapped("Open your Mission: Impossible (USA) N64 ROM. The editor reads every level, map, texture, model and sound from it, right here on your computer. No game data comes with the program.");
#endif
    ImGui::PopStyleColor(); ImGui::Spacing();
    ImGui::PushStyleVar(ImGuiStyleVar_FramePadding, ImVec2(S(12), S(14)));
    ImGui::PushStyleColor(ImGuiCol_Button, V4(ACC)); ImGui::PushStyleColor(ImGuiCol_ButtonHovered, V4(0xffa04f)); ImGui::PushStyleColor(ImGuiCol_ButtonActive, V4(0xffb877)); ImGui::PushStyleColor(ImGuiCol_Text, V4(0x1d0d00));
    ImGui::PushFont(F.bold);
    if (ImGui::Button("Choose ROM", ImVec2(cw, 0))) {
        std::string p = openFileDialog("Choose your Mission: Impossible (USA) ROM", "N64 ROMs", "*.z64;*.n64;*.v64;*.rom;*.bin");
        if (!p.empty()) { std::string err; gateMsg = "Reading the ROM..."; if (!openRom(p, err)) gateMsg = err; }
    }
    ImGui::PopFont(); ImGui::PopStyleColor(4); ImGui::PopStyleVar();
    if (!gateMsg.empty()) { ImGui::PushFont(F.bold); ImGui::TextWrapped("%s", gateMsg.c_str()); ImGui::PopFont(); }
    ImGui::Spacing();
#ifdef __ANDROID__
    Muted("Works with the original USA cartridge dump (.z64, .n64 or .v64). The editor keeps its own copy, so you only choose it once. Edits you make go to the MI64 Recomp app, which applies them when a level loads.");
#else
    Muted("Works with the original USA cartridge dump (.z64, .n64 or .v64). You can also drop the ROM file onto this window. Edits you make go to the MI64 Recomp app, which applies them when a level loads.");
#endif
    ImGui::PopTextWrapPos(); ImGui::EndGroup();
    ImGui::End(); ImGui::PopStyleColor();
}

// ---------- the whole window ----------
void frame(int wi, int hi) {
    float w = (float)wi, h = (float)hi;
    if (!romOk) { set3dRect(0, 0, 0, 0, false); gate(w, h); return; }
    ImGui::SetNextWindowPos(ImVec2(0, 0)); ImGui::SetNextWindowSize(ImVec2(w, h));
    ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(0, 0));
    ImGui::Begin("##main", nullptr, ImGuiWindowFlags_NoDecoration | ImGuiWindowFlags_NoMove | ImGuiWindowFlags_NoSavedSettings | ImGuiWindowFlags_NoBackground | ImGuiWindowFlags_NoBringToFrontOnFocus | ImGuiWindowFlags_NoScrollbar | ImGuiWindowFlags_NoScrollWithMouse);
    ImGui::PopStyleVar();
    compact = h < S(660) || w < S(980);
    { static int lastPick = -2; static Sel lastSel; bool changed = picked != lastPick || !(app::sel == lastSel);   // a new selection brings the panel back
      if (changed && (picked >= 0 || app::sel.kind)) showAside = true; lastPick = picked; lastSel = app::sel; }
    // header: drawn into its own channel so its background can go under its text
    ImDrawList* dl = ImGui::GetWindowDrawList();
    dl->ChannelsSplit(2); dl->ChannelsSetCurrent(1);
    ImVec2 top = ImGui::GetCursorScreenPos();
    header(w);
    float hh = ImGui::GetCursorScreenPos().y - top.y;
    dl->ChannelsSetCurrent(0); dl->AddRectFilled(top, ImVec2(top.x + w, top.y + hh), C(HEAD));
    dl->ChannelsMerge();
    float asideW = compact && !showAside ? 0.f : std::min(S(compact ? 340 : 370), w * 0.42f), bodyY = top.y + hh, bodyH = h - bodyY;
    mapPos = ImVec2(0, bodyY); mapSize = ImVec2(w - asideW, bodyH);
    // map area
    ImGui::SetCursorScreenPos(mapPos);
    ImGui::BeginChild("##map", mapSize, ImGuiChildFlags_None, ImGuiWindowFlags_NoBackground | ImGuiWindowFlags_NoScrollbar | ImGuiWindowFlags_NoScrollWithMouse);
    if (mode3d) {
        set3dRect((int)mapPos.x, (int)mapPos.y, (int)mapSize.x, (int)mapSize.y, true);
        pad3d();   // first, so its buttons take the clicks instead of the view behind them
        pickBar();
        ImGui::SetCursorScreenPos(mapPos);
        ImGui::InvisibleButton("##v3", mapSize, ImGuiButtonFlags_MouseButtonLeft | ImGuiButtonFlags_MouseButtonRight | ImGuiButtonFlags_MouseButtonMiddle);
        input3d(ImGui::GetIO().MousePos.x - mapPos.x, ImGui::GetIO().MousePos.y - mapPos.y, ImGui::IsItemHovered());
    } else {
        set3dRect(0, 0, 0, 0, false);
        drawMap2d();
        pickBar();
        ImGui::SetCursorScreenPos(mapPos);
        ImGui::InvisibleButton("##v2", ImVec2(mapSize.x, mapSize.y - S(60)));
        input2d();
    }
    if (showPl || true) legend();
    ImGui::EndChild();
    // side panel
    if (asideW > 0) {
    ImGui::SetCursorScreenPos(ImVec2(w - asideW, bodyY));
    ImGui::PushStyleColor(ImGuiCol_ChildBg, V4(PANEL)); ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(S(18), S(18)));
    ImGui::BeginChild("##aside", ImVec2(asideW, bodyH), ImGuiChildFlags_AlwaysUseWindowPadding, 0);
    ImGui::GetWindowDrawList()->AddLine(ImVec2(w - asideW, bodyY), ImVec2(w - asideW, h), C(LINE));
    ImGui::PopStyleVar();
    aside();
    ImGui::EndChild(); ImGui::PopStyleColor();
    }
    if (ovl != Ovl::None) ImGui::GetWindowDrawList()->AddRectFilled(ImVec2(0, 0), ImVec2(w, h), IM_COL32(0, 0, 0, 140));
    ImGui::End();
    overlay(w, h);
}

}  // namespace app
