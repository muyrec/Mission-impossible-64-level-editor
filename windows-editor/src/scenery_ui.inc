// Scenery pieces, map objects and collision boxes on the 2D map and in the side panel (included into ui.cpp,
// after the 2D map helpers). Works the same way as the web editor's page.

static void P2Wf(ImVec2 p, double& x, double& z) { const Map2D* m = mesh2(); double k = m->w / (m->x1 - m->x0); x = (p.x - mapPos.x - view.tx) / view.s / k + m->x0; z = (p.y - mapPos.y - view.ty) / view.s / k + m->z0; }
static double pxWorld() { const Map2D* m = mesh2(); return 1.0 / (view.s * m->w / (m->x1 - m->x0)); }   // world units per screen pixel
static bool inTri(double x, double z, const Tri3& t) {
    auto s = [&](const P3& a, const P3& b) { return (x - b.x) * (a.z - b.z) - (a.x - b.x) * (z - b.z); };
    double d1 = s(t[0], t[1]), d2 = s(t[1], t[2]), d3 = s(t[2], t[0]);
    return !((d1 < 0 || d2 < 0 || d3 < 0) && (d1 > 0 || d2 > 0 || d3 > 0));
}
static double segDist(double x, double z, const P3& a, const P3& b) {
    double vx = b.x - a.x, vz = b.z - a.z, L2 = vx * vx + vz * vz, k = L2 ? ((x - a.x) * vx + (z - a.z) * vz) / L2 : 0; k = std::max(0.0, std::min(1.0, k));
    return std::hypot(x - a.x - k * vx, z - a.z - k * vz);
}
// what you see from above at a point: the highest surface under it, or a wall or fence (seen edge-on) running past it
static Sel hitPiece2d(ImVec2 p) {
    double wx, wz; P2Wf(p, wx, wz); double tol = 12 * uiScale * pxWorld();
    Sel best, edge; double by = -1e18, ey = -1e18, ed = 1e18;
    for (auto& it : sceneryItems(Lv().L->map)) {
        const double* b = it.bb; if (wx < b[0] - tol || wx > b[3] + tol || wz < b[2] - tol || wz > b[5] + tol) continue;
        double top = b[4] - (it.hidden ? 1e6 : 0);
        for (auto& t : it.tris) {
            if (inTri(wx, wz, t)) { double yy = (t[0].y + t[1].y + t[2].y) / 3 - (it.hidden ? 1e6 : 0); if (yy > by) { by = yy; best = it.sel; } }
            else if (top >= ey) for (int e = 0; e < 3; e++) { double d = segDist(wx, wz, t[e], t[(e + 1) % 3]); if (d < tol && (top > ey || d < ed)) { ey = top; ed = d; edge = it.sel; } }
        }
    }
    return edge.kind && (!best.kind || ey > by + 1) ? edge : best;
}
static Sel hitBox2d(ImVec2 p) {
    double wx, wz; P2Wf(p, wx, wz); int best = -1; double ba = 1e30;
    for (auto& b : boxList(Lv())) if (wx >= b.r[0] && wx <= b.r[3] && wz >= b.r[2] && wz <= b.r[4]) { double a = (double)(b.r[3] - b.r[0]) * (b.r[4] - b.r[2]) + (b.gone ? 1e15 : 0); if (a < ba) { ba = a; best = b.i; } }
    Sel s; if (best >= 0) { s.kind = SEL_BOX; s.m = Lv().L->map; s.i = best; } return s;
}
static Sel hitNamed2d(ImVec2 p) {
    Sel s; float bd = 22 * uiScale;
    if (hideCat.count("Object")) return s;
    for (auto& n : namedList(Lv())) { ImVec2 a = W2P(n.x, n.z); float d = std::hypot(a.x - p.x, a.y - p.y); if (d < bd) { bd = d; s = {SEL_NAMED, Lv().L->map, n.k}; } }
    return s;
}
// box corner under the pointer (selected box only): 0..3 = x0z0, x1z0, x1z1, x0z1
static int boxCorner2d(int i, ImVec2 p) {
    auto L = boxList(Lv()); if (i < 0 || i >= (int)L.size()) return -1; const BoxNow& b = L[i];
    double c[4][2] = {{(double)b.r[0], (double)b.r[2]}, {(double)b.r[3], (double)b.r[2]}, {(double)b.r[3], (double)b.r[4]}, {(double)b.r[0], (double)b.r[4]}};
    for (int k = 0; k < 4; k++) { ImVec2 a = W2P(c[k][0], c[k][1]); if (std::hypot(a.x - p.x, a.y - p.y) < 18 * uiScale) return k; }
    return -1;
}
static void triPath(ImDrawList* dl, const Tri3& t) { for (int k = 0; k < 3; k++) dl->PathLineTo(W2P(t[k].x, t[k].z)); }
static void drawScenery2d(ImDrawList* dl) {
    if (editing && pm == PM::Scen)
        for (auto& it : sceneryItems(Lv().L->map)) if (it.hidden) for (auto& t : it.tris) for (int e = 0; e < 3; e++) dashLine(dl, W2P(t[e].x, t[e].z), W2P(t[(e + 1) % 3].x, t[(e + 1) % 3].z), 5, 4, C(RED, 204), 1.2f);
    if (sel.kind != SEL_PIECE && sel.kind != SEL_COPY) return;
    for (auto& t : selTris(sel)) { triPath(dl, t); dl->PathFillConvex(C(ACC, 85)); triPath(dl, t); dl->PathStroke(C(0xffb020), ImDrawFlags_Closed, 1.6f); }
}
static void drawBoxes2d(ImDrawList* dl) {
    int s = sel.kind == SEL_BOX ? sel.i : -1;
    for (auto& b : boxList(Lv())) {
        ImVec2 p0 = W2P(b.r[0], b.r[2]), p1 = W2P(b.r[3], b.r[4]), a(std::min(p0.x, p1.x), std::min(p0.y, p1.y)), c(std::max(p0.x, p1.x), std::max(p0.y, p1.y));
        if (b.i == s) dl->AddRectFilled(a, c, C(ACC, 68));
        ImU32 col = b.i == s ? C(0xffb020) : b.gone ? C(RED) : b.added ? C(0xffffff) : b.changed ? C(0xb8f0ff) : C(BOX, 204); float th = b.i == s ? 2.5f : 1.2f;
        if (b.gone || b.added) { float d = b.gone ? 5.f : 3.f, g = b.gone ? 4.f : 3.f; dashLine(dl, a, ImVec2(c.x, a.y), d, g, col, th); dashLine(dl, ImVec2(c.x, a.y), c, d, g, col, th); dashLine(dl, c, ImVec2(a.x, c.y), d, g, col, th); dashLine(dl, ImVec2(a.x, c.y), a, d, g, col, th); }
        else dl->AddRect(a, c, col, 0, 0, th);
    }
    if (s >= 0 && editing && pm == PM::Box) {
        auto L = boxList(Lv()); if (s < (int)L.size() && !L[s].gone) {
            const BoxNow& b = L[s]; double cs[4][2] = {{(double)b.r[0], (double)b.r[2]}, {(double)b.r[3], (double)b.r[2]}, {(double)b.r[3], (double)b.r[4]}, {(double)b.r[0], (double)b.r[4]}};
            for (auto& c : cs) { ImVec2 p = W2P(c[0], c[1]); float h = 6 * uiScale; dl->AddRectFilled(ImVec2(p.x - h, p.y - h), ImVec2(p.x + h, p.y + h), C(0xffffff)); dl->AddRect(ImVec2(p.x - h, p.y - h), ImVec2(p.x + h, p.y + h), C(0x1d0d00), 0, 0, 2); }
        }
    }
}
static void drawNamed2d(ImDrawList* dl) {
    if (hideCat.count("Object")) return;
    float rad = std::max(5.f, std::min(11.f, 4 + view.s * 3.5f)) * uiScale;
    for (auto& n : namedList(Lv())) {
        ImVec2 c = W2P(n.x, n.z); bool s = sel.kind == SEL_NAMED && sel.i == n.k; float a = n.ry * (float)M_PI / 180, r = s ? rad + 3 : rad;
        if (n.moved) { ImVec2 o = W2P(n.o.x, n.o.z); dashLine(dl, o, c, 4, 4, C(0xffffff, 176), 1.5f); }
        dl->AddLine(c, ImVec2(c.x + std::sin(a) * r * 2, c.y + std::cos(a) * r * 2), C(0xffffff, 192), 2 * uiScale);
        ImVec2 q[4] = {ImVec2(c.x, c.y - r * 1.25f), ImVec2(c.x + r * 1.25f, c.y), ImVec2(c.x, c.y + r * 1.25f), ImVec2(c.x - r * 1.25f, c.y)};
        dl->AddConvexPolyFilled(q, 4, s ? C(0xffffff) : C(catColor("Object"))); dl->AddPolyline(q, 4, C(0x1d0d00), ImDrawFlags_Closed, 2);
    }
}
// ---- dragging the new kinds ----
static struct Drag2 { bool on = false, moved = false; int kind = 0; Sel s; double w0x = 0, w0z = 0; Xf t0; int r0[5]{}; int dir = 0, k = -1; bool added = false; NamedEd o{}; } D2;
static bool startDrag2d(ImVec2 p) {
    double wx, wz; P2Wf(p, wx, wz); EdLevel& l = Lv(); D2 = Drag2();
    D2.w0x = wx; D2.w0z = wz;
    if (pm == PM::Obj && showPl) { Sel n = hitNamed2d(p); if (n.kind) { auto c = namedNow(l, n.i); select(n); D2.on = true; D2.kind = SEL_NAMED; D2.s = n; D2.o = {c->x, c->y, c->z, c->ry}; return true; } }
    if (pm == PM::Scen && (sel.kind == SEL_PIECE || sel.kind == SEL_COPY)) {
        Sel h = hitPiece2d(p); Xf t; const Piece* pc = selPiece(sel, t);
        if (h == sel && pc && !pc->dup) { D2.on = true; D2.kind = SEL_PIECE; D2.s = sel; D2.t0 = t; return true; }
    }
    if (pm == PM::Box && sel.kind == SEL_BOX) {
        auto L = boxList(l); if (sel.i < (int)L.size() && !L[sel.i].gone) {
            const BoxNow& b = L[sel.i]; int k = boxCorner2d(sel.i, p);
            if (k >= 0 || (wx >= b.r[0] && wx <= b.r[3] && wz >= b.r[2] && wz <= b.r[4])) {
                D2.on = true; D2.kind = SEL_BOX; D2.s = sel; D2.k = k; memcpy(D2.r0, b.r, sizeof D2.r0); D2.dir = b.dir; D2.added = b.added; return true;
            }
        }
    }
    return false;
}
static void moveDrag2(double wx, double wz) {
    int ddx = (int)jsRound(wx - D2.w0x), ddz = (int)jsRound(wz - D2.w0z); if (ddx || ddz) D2.moved = true;
    EdLevel& l = Lv();
    if (D2.kind == SEL_NAMED) { NamedEd e = D2.o; e.x += ddx; e.z += ddz; SC[l.L->map].n[D2.s.i] = e; }
    else if (D2.kind == SEL_PIECE) { Xf t = D2.t0; t.dx = clamp16(D2.t0.dx + ddx); t.dz = clamp16(D2.t0.dz + ddz); setPieceT(D2.s, t); }
    else if (D2.kind == SEL_BOX) {
        int r[5]; memcpy(r, D2.r0, sizeof r);
        if (D2.k < 0) { r[0] += ddx; r[3] += ddx; r[2] += ddz; r[4] += ddz; for (int& v : r) v = clamp16(v); }
        else { int xi = D2.k == 0 || D2.k == 3 ? 0 : 3, zi = D2.k < 2 ? 2 : 4; r[xi] = clamp16(r[xi] + ddx); r[zi] = clamp16(r[zi] + ddz); }
        setBox(l, D2.s.i, r, D2.added ? D2.dir : -1);
    }
}
static void endDrag2() {
    EdLevel& l = Lv();
    if (D2.kind == SEL_NAMED) {
        auto& E = SC[l.L->map]; auto f = E.n.find(D2.s.i); const Scenery* S = scenery(l.L->map);
        if (f != E.n.end() && S) { const Named& o = S->named[D2.s.i]; if (f->second.x == o.x && f->second.y == o.y && f->second.z == o.z && f->second.ry == o.ry) E.n.erase(f); }
        if (D2.moved) scChanged(false);
    } else if (D2.kind == SEL_PIECE) {
        if (!D2.moved) return;
        Xf t1; selPiece(D2.s, t1); carryMove(l, D2.s, D2.t0, t1); if (D2.s.kind == SEL_PIECE) cleanPiece(D2.s.m, D2.s.i); scChanged();
    } else if (D2.kind == SEL_BOX) { if (D2.moved) bxChanged(); }
}
static void tap2d(ImVec2 p) {
    if (editing && pm == PM::Scen) { Sel h = hitPiece2d(p); if (h.kind) select(h); else { clearSel(); picked = -1; } return; }
    if (editing && pm == PM::Box) { Sel h = hitBox2d(p); if (h.kind) select(h); else { clearSel(); picked = -1; } return; }
    int h = showPl ? hit(p, 28 * uiScale) : -1;
    if (h >= 0) { clearSel(); picked = h; return; }
    Sel n = showPl ? hitNamed2d(p) : Sel(); if (n.kind) { select(n); return; }
    Sel b = showBx ? hitBox2d(p) : Sel(); if (b.kind) { select(b); return; }
    clearSel(); picked = -1;
}
// ---- the bar that says what Edit works on, and the hint under it ----
static void pickBar() {
    if (!editing) return;
    ImGui::SetCursorScreenPos(ImVec2(mapPos.x + S(8), mapPos.y + S(8)));
    ImGui::PushStyleVar(ImGuiStyleVar_ItemSpacing, ImVec2(0, 0)); ImGui::PushStyleVar(ImGuiStyleVar_FrameRounding, 0);
    const char* names[3] = {"Markers", "Scenery", "Collision"}; PM modes[3] = {PM::Obj, PM::Scen, PM::Box};
    for (int i = 0; i < 3; i++) {
        bool on = pm == modes[i]; if (i) ImGui::SameLine();
        ImGui::PushStyleColor(ImGuiCol_Button, on ? V4(ACC) : V4(0x151d4d, 0.9f)); ImGui::PushStyleColor(ImGuiCol_ButtonHovered, on ? V4(ACC) : V4(0x1f2a6a)); ImGui::PushStyleColor(ImGuiCol_Text, on ? V4(0x1d0d00) : V4(0xcdd6ff));
        ImGui::PushFont(F.bold);
        if (ImGui::Button((std::string(names[i]) + "##pm").c_str(), ImVec2(0, S(40))) && !on) { pm = modes[i]; clearSel(); picked = -1; }
        ImGui::PopFont(); ImGui::PopStyleColor(3);
    }
    ImGui::PopStyleVar(2);
    static const char* H[3][2] = {{"Edit markers: drag a marker or a map object to move it", "3D edit: drag a marker or a model to move it"},
        {"Edit scenery: click a piece to select it, then drag it", "3D scenery: click a piece to select it, then drag it"}, {"Edit collision: click a box, then drag it or its corners", "3D collision: click a box, then drag it"}};
    const char* hint = H[(int)pm][mode3d ? 1 : 0];
    ImVec2 ts = ImGui::CalcTextSize(hint); ImVec2 p(mapPos.x + S(8), mapPos.y + S(56));
    ImGui::GetWindowDrawList()->AddRectFilled(p, ImVec2(p.x + ts.x + S(20), p.y + ts.y + S(8)), C(ACC), S(8));
    ImGui::GetWindowDrawList()->AddText(F.bold, F.bold->FontSize, ImVec2(p.x + S(10), p.y + S(4)), C(0x1d0d00), hint);
}
// ---- side panel for the new kinds ----
static std::string otherLevels(int m) {
    std::string s; for (auto& l : D) if (&l != &Lv() && l.L->map == m) s += (s.empty() ? "" : ", ") + lvlName(l);
    return s.empty() ? s : "This map is also used by " + s + "; scenery changes show there too.";
}
static void gridRow(const std::vector<std::pair<std::string, std::string>>& kv) {
    if (ImGui::BeginTable("##g2", 3, ImGuiTableFlags_SizingStretchSame)) {
        for (auto& x : kv) { ImGui::TableNextColumn(); Muted("%s", x.first.c_str()); ImGui::TextUnformatted(x.second.c_str()); }
        ImGui::EndTable();
    }
}
static int rnd(double v) { return (int)jsRound(v); }
static void sceneryPanel() {
    EdLevel& l = Lv();
    if (sel.kind == SEL_PIECE || sel.kind == SEL_COPY) {
        Xf t; const Piece* p = selPiece(sel, t); if (!p) { clearSel(); return; }
        Sel s = sel; SceneryEdits& E = SC[s.m]; bool hid = s.kind == SEL_PIECE && E.p.count(s.i) && E.p[s.i].hide;
        double bb[6]; trisBB(pieceTris(s.m, p->i, t), bb);
        int cx = rnd(p->c[0] + t.dx), cy = rnd(p->c[1] + t.dy), cz = rnd(p->c[2] + t.dz), ry = rnd(t.ry);
        BeginBox("##sel", 0x2a1a0c, ACC);
        ImGui::PushFont(F.title); ImGui::Text(s.kind == SEL_COPY ? "Copy of scenery piece %d" : "Scenery piece %d", p->i); ImGui::PopFont(); ImGui::SameLine(); ImGui::SetCursorPosY(ImGui::GetCursorPosY() + S(4));
        Tag(hid ? "Hidden" : ("Map " + std::to_string(s.m)).c_str(), 0x9fb2ff);
        gridRow({{"Width", std::to_string(rnd(bb[3] - bb[0]))}, {"Depth", std::to_string(rnd(bb[5] - bb[2]))}, {"Height", std::to_string(rnd(bb[4] - bb[1]))},
                 {"Centre X", std::to_string(cx)}, {"Centre Y", std::to_string(cy)}, {"Centre Z", std::to_string(cz)}, {"Turned", std::to_string(ry) + "°"}, {"Triangles", std::to_string(p->tris.size())}});
        if (p->dup) Warn("The map draws this piece in two places from the same data, so it can't be changed on its own.");
        else if (editing) {
            int on = (int)boxesOn(l, s.m, p->i, t).size(); bool changed = false; Xf t1 = t;
            if (ImGui::BeginTable("##pf", 2, ImGuiTableFlags_SizingStretchSame)) {
                const char* K[4] = {"Centre X", "Centre Y (height)", "Centre Z", "Turn °"}; int V[4] = {cx, cy, cz, ry};
                for (int i = 0; i < 4; i++) { ImGui::TableNextColumn(); Muted("%s", K[i]); ImGui::SetNextItemWidth(-1); int v = V[i];
                    if (NumField((std::string("##pc") + std::to_string(i)).c_str(), v)) {
                        changed = true;
                        if (i == 0) t1.dx = clamp16(v) - rnd(p->c[0]); else if (i == 1) t1.dy = clamp16(v) - rnd(p->c[1]); else if (i == 2) t1.dz = clamp16(v) - rnd(p->c[2]); else t1.ry = ((v % 360) + 360) % 360;
                    } }
                ImGui::EndTable();
            }
            if (changed) { setPieceT(s, t1); carryMove(l, s, t, t1); scChanged(); }
            std::string cl = "Floors on it go with it" + (on ? " (" + std::to_string(on) + " collision box" + (on > 1 ? "es)" : ")") : std::string(" (none on it)"));
            if (ImGui::Checkbox(cl.c_str(), &carryOn)) saveEdits();
            if (s.kind == SEL_PIECE) {
                if (Button(hid ? "Show" : "Hide")) {
                    if (carryOn) {
                        if (!hid) { auto L = boxList(l); std::vector<int> on2 = boxesOn(l, s.m, p->i, t); int n0 = (int)l.L->boxes.size();
                            std::vector<int> rmAdds; for (int bi : on2) { if (L[bi].added) rmAdds.push_back(bi - n0); else if (std::find(l.bx.d.begin(), l.bx.d.end(), bi) == l.bx.d.end()) l.bx.d.push_back(bi); }
                            std::sort(rmAdds.rbegin(), rmAdds.rend()); for (int j : rmAdds) l.bx.a.erase(l.bx.a.begin() + j); }
                        else { double b2[6]; trisBB(pieceTris(s.m, p->i, t), b2); const double M = 48; auto L = boxList(l);
                            l.bx.d.erase(std::remove_if(l.bx.d.begin(), l.bx.d.end(), [&](int i) { const int* r = L[i].r; return r[0] >= b2[0] - M && r[3] <= b2[3] + M && r[2] >= b2[2] - M && r[4] <= b2[5] + M && r[1] >= b2[1] - M && r[1] <= b2[4] + M; }), l.bx.d.end()); }
                    }
                    E.p[s.i].hide = !hid; cleanPiece(s.m, s.i); scChanged(); EndBox(); return;
                }
                ImGui::SameLine();
            }
            if (Button("Copy")) {
                double b2[6]; trisBB(pieceTris(s.m, p->i, t), b2); int sh = std::max(150, std::min(1500, rnd((b2[3] - b2[0]) * 1.2)));
                CopyEd nc; nc.i = p->i; nc.t = t; nc.t.dx += sh; E.c.push_back(nc);
                if (carryOn) { auto L = boxList(l); for (int bi : boxesOn(l, s.m, p->i, t)) { BoxEd r = carryRect(*p, L[bi], t, nc.t); l.bx.a.push_back({L[bi].src, r}); } }
                select({SEL_COPY, s.m, (int)E.c.size() - 1}); status = "Copy added next to it. Drag it where you want it."; scChanged(); EndBox(); return;
            }
            if (s.kind == SEL_COPY) {
                ImGui::SameLine();
                if (Button("Delete copy")) {
                    if (carryOn) { auto L = boxList(l); int n0 = (int)l.L->boxes.size(); std::vector<int> rm; for (int bi : boxesOn(l, s.m, p->i, t)) if (L[bi].added) rm.push_back(bi - n0);
                        std::sort(rm.rbegin(), rm.rend()); for (int j : rm) l.bx.a.erase(l.bx.a.begin() + j); }
                    E.c.erase(E.c.begin() + s.i); clearSel(); scChanged(); EndBox(); return;
                }
            } else if (t.moved() || hid) {
                ImGui::SameLine();
                if (Button("Undo this piece")) {
                    carryMove(l, s, t, Xf());
                    if (hid && carryOn) { const double M = 48; auto L = boxList(l);
                        l.bx.d.erase(std::remove_if(l.bx.d.begin(), l.bx.d.end(), [&](int i) { const int* r = L[i].r; return r[0] >= p->bb[0] - M && r[3] <= p->bb[3] + M && r[2] >= p->bb[2] - M && r[4] <= p->bb[5] + M; }), l.bx.d.end()); }
                    E.p.erase(s.i); scChanged(); EndBox(); return;
                }
            }
            if (std::hypot(t.dx, t.dz) > 3000) Warn("This piece is far from where it started. The game picks what to draw by area, so it may vanish from some camera angles. Copies have the same limit.");
        } else Muted("Turn on Edit to move, turn, hide or copy it.");
        std::string o = otherLevels(s.m); if (!o.empty()) Muted("%s", o.c_str());
        EndBox(); return;
    }
    if (sel.kind == SEL_NAMED) {
        auto n = namedNow(l, sel.i); if (!n) { clearSel(); return; }
        BeginBox("##sel", 0x2a1a0c, ACC);
        ImGui::PushFont(F.title); ImGui::Text("Map object %s", n->name.c_str()); ImGui::PopFont(); ImGui::SameLine(); ImGui::SetCursorPosY(ImGui::GetCursorPosY() + S(4)); Tag("Object", catColor("Object"));
        gridRow({{"X", std::to_string(n->x)}, {"Y (height)", std::to_string(n->y)}, {"Z", std::to_string(n->z)}, {"Heading", std::to_string(n->ry) + "°"}});
        if (editing) {
            NamedEd e{n->x, n->y, n->z, n->ry}; int* P[4] = {&e.x, &e.y, &e.z, &e.ry}; const char* K[4] = {"X", "Y (height)", "Z", "Heading °"}; bool ch = false;
            if (ImGui::BeginTable("##nf", 2, ImGuiTableFlags_SizingStretchSame)) {
                for (int i = 0; i < 4; i++) { ImGui::TableNextColumn(); Muted("%s", K[i]); ImGui::SetNextItemWidth(-1); int v = *P[i]; if (NumField((std::string("##nc") + std::to_string(i)).c_str(), v)) { *P[i] = i == 3 ? ((v % 360) + 360) % 360 : v; ch = true; } }
                ImGui::EndTable();
            }
            if (ch) { auto& En = SC[sel.m].n; if (e.x == n->o.x && e.y == n->o.y && e.z == n->o.z && e.ry == n->o.ry) En.erase(sel.i); else En[sel.i] = e; scChanged(false); }
            if (n->moved) { if (Button("Undo this object")) { SC[sel.m].n.erase(sel.i); scChanged(false); EndBox(); return; } Muted("Was %d, %d, %d, heading %d°", n->o.x, n->o.y, n->o.z, n->o.ry); }
        }
        Muted("Shown by");
        for (int j : n->props) ImGui::BulletText("%s (script %d)", latin1ToUtf8(l.props[j].p.label).c_str(), l.props[j].p.script);
        Muted("The map keeps this object's position; the level's scripts only say when to show it. Things stacked on it by a script move with it.");
        std::string o = otherLevels(sel.m); if (!o.empty()) Muted("%s", o.c_str());
        EndBox(); return;
    }
    if (sel.kind == SEL_BOX) {
        auto L = boxList(l); if (sel.i < 0 || sel.i >= (int)L.size()) { clearSel(); return; }
        BoxNow b = L[sel.i]; int n0 = (int)l.L->boxes.size();
        BeginBox("##sel", 0x2a1a0c, ACC);
        ImGui::PushFont(F.title); if (b.added) ImGui::TextWrapped("Added collision box (copy of box %d)", b.src); else ImGui::Text("Collision box %d", b.i); ImGui::PopFont();
        Tag(b.gone ? "Deleted" : "Walkable area", BOX);
        gridRow({{"X from", std::to_string(b.r[0])}, {"X to", std::to_string(b.r[3])}, {"Floor", std::to_string(b.r[1])}, {"Z from", std::to_string(b.r[2])}, {"Z to", std::to_string(b.r[4])},
                 {"Size", std::to_string(b.r[3] - b.r[0]) + " x " + std::to_string(b.r[4] - b.r[2])}});
        if (b.slope) { static const char* EDGE[4] = {"+X", "-X", "+Z", "-Z"}; char sl[32]; snprintf(sl, sizeof sl, "%g", b.slope); Muted("Ramp: the floor height is %d at the %s edge and changes by %s per unit across the box.", b.r[1], EDGE[b.dir & 3], sl); }
        if (editing) {
            if (!b.gone) {
                int r[5]; memcpy(r, b.r, sizeof r); bool ch = false;
                if (ImGui::BeginTable("##bf", 2, ImGuiTableFlags_SizingStretchSame)) {
                    const char* K[5] = {"X from", "X to", "Z from", "Z to", "Floor height"}; int idx[5] = {0, 3, 2, 4, 1};
                    for (int i = 0; i < 5; i++) { ImGui::TableNextColumn(); Muted("%s", K[i]); ImGui::SetNextItemWidth(-1); int v = r[idx[i]]; if (NumField((std::string("##bc") + std::to_string(i)).c_str(), v)) { r[idx[i]] = clamp16(v); ch = true; } }
                    ImGui::EndTable();
                }
                if (ch) { setBox(l, sel.i, r, b.added ? b.dir : -1); bxChanged(); }
            }
            if (b.gone) { if (Button("Restore")) { l.bx.d.erase(std::remove(l.bx.d.begin(), l.bx.d.end(), sel.i), l.bx.d.end()); bxChanged(); EndBox(); return; } }
            else {
                if (Button("Copy")) { int w = b.r[3] - b.r[0]; BoxAdd a; a.s = b.src; a.b = {{b.r[0] + w + 40, b.r[1], b.r[2], b.r[3] + w + 40, b.r[4]}, b.dir}; l.bx.a.push_back(a);
                    select({SEL_BOX, l.L->map, n0 + (int)l.bx.a.size() - 1}); status = "Copy added next to it. Drag it where you want it."; bxChanged(); EndBox(); return; }
                ImGui::SameLine();
                if (b.added) { if (Button("Remove copy")) { l.bx.a.erase(l.bx.a.begin() + (sel.i - n0)); clearSel(); bxChanged(); EndBox(); return; } }
                else if (Button("Delete")) { l.bx.d.push_back(sel.i); bxChanged(); EndBox(); return; }
                if (!b.added && b.changed) { ImGui::SameLine(); if (Button("Undo this box")) { l.bx.e.erase(sel.i); bxChanged(); EndBox(); return; } }
            }
        }
        Muted("A collision box is floor that Ethan and the guards can walk on, not a wall. Buildings stand in the gaps between boxes. Ethan steps up only a little, so a floor far above him is a ledge he can't climb, and raising the floor under his start can end the mission at once.");
        EndBox(); return;
    }
}
